#ifndef CHRONOMIX_H
#define CHRONOMIX_H

#include <stdint.h>


/* Group the string and weight together */
typedef struct {
	char *name;
	double weight;
} chmx_Item;

typedef struct {
	chmx_Item *items;
	uint64_t count;
	int allocated;
	double total_weight;
} chmx_Pool;

chmx_Pool chmx_load_from_file(const char *filepath, int *err);

void chmx_free_pool(chmx_Pool *pool);

/* Replaced unbiased_index with a weighted version */
uint64_t chmx_weighted_index(uint64_t timestamp, uint64_t seed, chmx_Pool *pool);

char *chmx_error_str(int error);

#endif /* CHRONOMIX_H */
