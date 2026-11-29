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

typedef struct {
	double base_freq;
	double warp_ratio;
	double warp_amp;
	double gain;
} chmx_Gradient;

uint64_t chmx_splitmix64_seeded(uint64_t input, uint64_t seed);

chmx_Pool chmx_load_from_file(const char *filepath, int *err);

void chmx_free_pool(chmx_Pool *pool);

int chmx_parse_gradient(const char *str, chmx_Gradient *grad_s);

/* Replaced unbiased_index with a weighted version */
uint64_t chmx_weighted_index(uint64_t timestamp, uint64_t seed, const chmx_Pool *pool, const chmx_Gradient *gradient);

char *chmx_error_str(int error);

#endif /* CHRONOMIX_H */
