#include <stdio.h>
#include <stdint.h>
#include <time.h>
#include "cli.h"
#include "chronomix.h"
#include "errors.h"
#include "chronobits.h"
#include "writers.h"

static int check_err(int err);

int main(int argc, char **argv) {
	int exit_code = 0;
	int err = CHMX_OK;
	chmx_Pool pool = {0};
	FILE *fp = stdout;
	chmx_Cli cli = chmx_cli_parse(argc, argv, &err);
	if (check_err(err)) {
		exit_code = 1;
		goto cleanup;
	}

	/* Setup loop states based on CLI configuration */
	uint64_t current_timestamp = cli.start_ts;
	uint64_t offset_seconds = cli.step;
	int total_iterations = cli.n;

	/* Determine where to source the items from */
	if (cli.itemfile) {
		pool = chmx_load_from_file(cli.itemfile, &err);
		if (check_err(err)) {
			exit_code = 1;
			goto cleanup;
		}
		/* Check for empty file */
		if (pool.count == 0) {
			fprintf(stderr, "\x1b[91mERROR:\x1b[0m "
					"Item file '%s' contains no valid "
					"entities.", cli.itemfile);
			exit_code = 1;
			goto cleanup;
		}
	} else {
		static chmx_Item dummy_items[] = {
			{"Legendary Sword of SplitMix", 0.1},
			{"Mystic Shield of Protection", 0.2},
			{"Ancient Potion of Speed", 0.4},
			{"Cursed Ring of Modulo Bias", 0.05},
			{"Boots of Unlimited Parallelism", 0.25}
		};

		pool.items = dummy_items;
		pool.count = sizeof(dummy_items) / sizeof(dummy_items[0]);
		pool.allocated = 0;
		pool.total_weight = 1.0;
		fprintf(stderr, "\x1b[93mNotice:\x1b[0m "
				"No item file specified. "
				"Using fallback dummy asset pool.\n");
	}

	/* open destination file */
	if (cli.outfile != NULL) {
		fp = fopen(cli.outfile, "w");
		if (fp == NULL) {
			fprintf(stderr, "\x1b[91mERROR:\x1b[0m "
					"Could not open output file '%s' "
					" for writing.\n", cli.outfile);
			exit_code = 1;
			goto cleanup;
		}
	}

	if ((cli.oflags & CHMX_OFLAG_MASK) == CHMX_OFLAG_HTML) {
		chmx_write_html_top(fp);
	}

	if (!(cli.oflags & CHMX_OFLAG_NOHEADER)) {
		chmx_write_header(fp, cli.oflags);
	}

	if ((cli.oflags & CHMX_OFLAG_MASK) == CHMX_OFLAG_HTML) {
	        chmx_write_html_middle(fp);
	}

	chmx_Gradient grad_storage = { 0 };
	chmx_Gradient *grad_active = &grad_storage;

	if (cli.gradient != NULL) {
		int ret = chmx_parse_gradient(cli.gradient, grad_active);
		if (ret != 0) {
			fprintf(stderr, "\x1b[91mERROR:\x1b[0m "
					"Could not parse gradient config: '%s'\n",
					cli.gradient);
			exit_code = 1;
			goto cleanup;
		}
	} else {
		grad_active = NULL;
	}

	for (int i = 0; i < total_iterations; i++) {
		/* Break down the current iteration timestamp */
		time_t raw_time = (time_t)current_timestamp;
		struct tm *time_info = localtime(&raw_time);
		if (!time_info) {
			fprintf(stderr, "\x1b[91mERROR:\x1b[0m "
					"Failed to break down timestamp.\n");
			exit_code = 1;
			goto cleanup;
		}

		/* Format the broken-down time into your custom output pattern */
		char output_buffer[128];
		size_t bytes_written = strftime(output_buffer, sizeof(output_buffer),
				cli.opattern, time_info);

		/* Map the uniform 64-bit space down to weighted entity indices */
		uint64_t selected_entity_idx = chmx_weighted_index(current_timestamp,
				cli.seed, &pool, grad_active);

		/* Main writer function */
		chmx_write_mix(fp, cli.oflags, i, output_buffer,
				pool.items[selected_entity_idx].name);

		if (!bytes_written) {
			fprintf(stderr, "\x1b[93mWarning:\x1b[0m "
					"The format pattern resulted in a string "
					"too large for the buffer.\n");
		}

		/* Advance timeline */
		current_timestamp += offset_seconds;
	}

	if ((cli.oflags & CHMX_OFLAG_MASK) == CHMX_OFLAG_HTML) {
		chmx_write_html_end(fp);
	}

	if (!(cli.oflags & CHMX_OFLAG_NOHEADER)) {
		chmx_write_end(fp, cli.oflags);
	}

cleanup:
	if (fp != NULL && fp != stdout && fp != stderr && fp != stdin) {
		if (fclose(fp) != 0) {
			fprintf(stderr, "\x1b[91mERROR:\x1b[0m "
					"Could not write to file.\n");
			exit_code = 1;
		}
	}

	chmx_free_pool(&pool);

	return exit_code;
}

static int check_err(int err) {
	if (err != CHMX_OK) {
		fprintf(stderr, "\x1b[91mERROR:\x1b[0m %s\n",
			chmx_error_str(err));
		return 1;
	}
	return 0;
}
