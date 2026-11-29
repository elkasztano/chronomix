#ifndef CLI_HDR
#define CLI_HDR
#include <stdint.h>

typedef struct {
	char *ipattern;
	char *opattern;
	char *start;
	char *gradient;
	uint64_t start_ts;
	uint64_t step;
	int n;
	char *itemfile;
	char *outfile;
	int error;
	uint8_t oflags;
	uint64_t seed;
} chmx_Cli;

chmx_Cli chmx_cli_parse(int argc, char **argv, int *err);

#endif
