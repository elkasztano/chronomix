#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "chronomix.h"
#include "errors.h"

/*
 * SplitMix64 PRNG Algorithm
 * Original concept by Steele, Lea, and Flood (2014).
 * Reference implementation by Sebastiano Vigna (2015), dedicated to the public domain.
 * https://prng.di.unimi.it/splitmix64.c
 */
uint64_t chmx_splitmix64_seeded(uint64_t input, uint64_t seed) {
	/* custom seedable implementation */
	uint64_t x = (input ^ (seed * 0xc4ceb9fe1a85ec53ULL));

	x *= 0x9e3779b97f4a7c15ULL;

	x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ULL;
	x = (x ^ (x >> 27)) * 0x94d049bb133111ebULL;
	return x ^ (x >> 31);
}

/* Converts the hash into a float [0.0, 1.0] and finds the weighted segment */
uint64_t chmx_weighted_index(uint64_t timestamp, uint64_t seed, chmx_Pool *pool) {
	if (pool->count == 0) return 0;

	uint64_t hash = chmx_splitmix64_seeded(timestamp, seed);

	/* Convert 64-bit hash to a double between 0.0 and 1.0 */
	double rand_fraction = (double)hash / (double)0xFFFFFFFFFFFFFFFFULL;

	/* Scale it to the total pool weight */
	double target = rand_fraction * pool->total_weight;

	/* Accumulate weights until we cross the target threshold */
	double accumulator = 0.0;
	for (uint64_t i = 0; i < pool->count; i++) {
		accumulator += pool->items[i].weight;
		if (accumulator >= target) {
			return i;
		}
	}

	/* Fallback in case of tiny floating point rounding errors */
	return pool->count - 1;
}

chmx_Pool chmx_load_from_file(const char *filepath, int *err) {
	chmx_Pool pool = {
		.items = NULL,
		.count = 0,
		.allocated = 1, /* Set early to enable chmx_free_pool */
		.total_weight = 0.0
	};

	FILE *file = fopen(filepath, "r");
	if (!file) {
		*err = CHMX_ERR_FILE;
		return pool;
	}

	char *line = NULL;
	size_t len = 0;
	ssize_t read;

	while ((read = getline(&line, &len, file)) != -1) {
		while (read > 0 && (line[read - 1] == '\n' ||
				   line[read - 1] == '\r')) {
			line[read - 1] = '\0';
			read--;
		}

		if (read == 0) {
			continue;
		}

		double weight = 1.0;
		char *comma = strchr(line, ',');

		if (comma) {
			*comma = '\0';
			weight = strtod(comma + 1, NULL);
		}

		chmx_Item *tmp = realloc(pool.items,
					 (pool.count + 1) *
					 sizeof(chmx_Item));
		if (!tmp) {
			*err = CHMX_ERR_NOMEM;
			chmx_free_pool(&pool);
			free(line);
			fclose(file);
			return pool;
		}
		pool.items = tmp;

		pool.items[pool.count].name = strdup(line);
		pool.items[pool.count].weight = weight;

		if (!pool.items[pool.count].name) {
			*err = CHMX_ERR_NOMEM;
			chmx_free_pool(&pool);
			free(line);
			fclose(file);
			return pool;
		}

		pool.total_weight += weight;
		pool.count++;
	}

	free(line);
	fclose(file);
	return pool;
}

void chmx_free_pool(chmx_Pool *pool) {
	if (!pool) return;
	if (!pool->allocated) return;

	if (pool->items) {
		for (uint64_t i = 0; i < pool->count; i++) {
			if (pool->items[i].name) {
				free(pool->items[i].name);
			}
		}
		free(pool->items);
		pool->items = NULL;
	}
	pool->count = 0;
	pool->total_weight = 0.0;
}

char *chmx_error_str(int error) {
	switch(error) {
		case CHMX_OK:
			return "No error.";
		case CHMX_ERR_NOMEM:
			return "Out of memory.";
		case CHMX_ERR_FILE:
			return "Could not open file.";
		case CHMX_ERR_NOMATCH:
			return "Date string does not match the format pattern.";
		case CHMX_ERR_EPOCH:
			return "Failed to convert parsed time components to Unix epoch.";
		case CHMX_ERR_INTERVAL:
			return "Could not parse time interval.";
		default:
			return "Unknown error.";
	}
}
