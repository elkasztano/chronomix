#define _XOPEN_SOURCE /* for strptime */
#include <stdio.h>
#include <getopt.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <ctype.h>

#include "cli.h"
#include "chronobits.h"
#include "errors.h"
#define VERSION "1.1"
#define CHMX_DEFAULT_INTERVAL 86400

void print_help_text(char *progname);
int parse_human_date(const char *date_str, const char *format_str, uint64_t *out_timestamp, int *err);
uint64_t parse_interval(const char *str, int *err);

void set_low_bits(uint8_t *x, uint8_t val);

chmx_Cli chmx_cli_parse(int argc, char **argv, int *err) {
	int c, option_index = 0;

	chmx_Cli cli;

	/* default values */
	cli.ipattern = "%Y-%m-%d %H:%M";
	cli.opattern = cli.ipattern;
	cli.gradient = NULL;
	cli.start = "now";
	cli.step = CHMX_DEFAULT_INTERVAL;

	/* default to local midnight as starting point */
	time_t now = time(NULL);
        struct tm *local_midnight = localtime(&now);
        local_midnight->tm_sec = 0;
        local_midnight->tm_min = 0;
        local_midnight->tm_hour = 0;
        cli.start_ts = (uint64_t)mktime(local_midnight);

	cli.n = 10;
	cli.itemfile = NULL;
	cli.outfile = NULL;
	cli.error = -1;
	cli.oflags = CHMX_OFLAG_TEXT;
	cli.seed = 0ULL;

	while( 1 ) {
		static struct option long_options[] = {
			{ "strftime-pattern", required_argument, 0, 'f' },
			{ "output-pattern", required_argument, 0, 'u' },
			{ "gradient", required_argument, 0, 'g'},
			{ "start-date", required_argument, 0, 's' },
			{ "step", required_argument, 0, 'p' },
			{ "count", required_argument, 0, 'n' },
			{ "item-file", required_argument, 0, 'i' },
			{ "out-file", required_argument, 0, 'O' },
			{ "seed", required_argument, 0, 'd' },
			{ "output-format", required_argument, 0, 'o' },
			{ "no-header", no_argument, 0, 'H' },
			{ "help", no_argument, 0, 'h' },
			{ "version", no_argument, 0, 'V' },
			{ 0, 0, 0, 0 }
		};

		c = getopt_long (argc, argv, "hVf:u:g:s:p:n:i:O:d:o:H", long_options, &option_index);

		if (c == -1)
			break;

		switch (c) {
			case 'f':
				cli.ipattern = optarg;
				break;
			case 'u':
				cli.opattern = optarg;
				break;
				case 'g':
				cli.gradient = optarg;
				break;
			case 's':
				cli.error = parse_human_date(optarg, cli.ipattern, &cli.start_ts, err);
				break;
			case 'p':
				cli.step = parse_interval(optarg, err);
				break;
			case 'n':
				cli.n = strtol(optarg, NULL, 10);
				break;
			case 'i':
				cli.itemfile = optarg;
				break;
			case 'O':
				cli.outfile = optarg;
				break;
			case 'd':
				cli.seed = strtoull(optarg, NULL, 10);
				break;
			case 'o':
				if (!strncmp(optarg, "text", 4))
					set_low_bits(&cli.oflags, CHMX_OFLAG_TEXT);
				else if (!strncmp(optarg, "verbose", 7))
					set_low_bits(&cli.oflags, CHMX_OFLAG_VERB);
				else if (!strncmp(optarg, "html", 4))
					set_low_bits(&cli.oflags, CHMX_OFLAG_HTML);
				else if (!strncmp(optarg, "tsv", 3))
					set_low_bits(&cli.oflags, CHMX_OFLAG_TSV);
				break;
			case 'H':
				cli.oflags |= CHMX_OFLAG_NOHEADER;
				break;
			case 'h':
				print_help_text(*argv);
				exit(0);
			case 'V':
				printf("Chronomix %s\n", VERSION);
				exit(0);
			case '?':
				print_help_text(*argv);
				exit(1);
			default:
				print_help_text(*argv);
				exit(1);
		}
	}

	/* handle start time for arbitrary interval */
	if (cli.step != 0) {
		time_t elapsed = now - cli.start_ts;
		time_t steps = elapsed / (time_t)cli.step;
		cli.start_ts = (uint64_t)(cli.start_ts + (steps * (time_t)cli.step));
	}

	return(cli);

}

void print_help_text(char *progname) {
	printf("Usage: %s [OPTIONS]\n\n"
	       "Options:\n"
	       "  -f, --strftime-pattern=PATTERN  Strftime pattern for start date\n"
	       "                                  [default: '%%Y-%%m-%%d %%H:%%M']\n"
	       "  -n, --count=N                   Number of events to generate [default: 10]\n"
	       "  -u, --output-pattern=PATTERN    Strftime pattern for date output\n"
	       "  -s, --start-date=DATE           Human-readable start date [default: 'now']\n"
	       "  -p, --step=INTERVAL             Time step duration (e.g., '7800', '2h10m', '1d12h')\n"
	       "                                  Units: s, m, h, d, w [default: 86400]\n"
	       "  -i, --item-file=FILE            Line-based input file containing items\n"
	       "  -O, --out-file=FILE             Output file path [default: stdout]\n"
	       "  -o, --output-format=FORMAT      Output format: 'text', 'html', 'verbose', 'tsv'\n"
	       "                                  [default: 'text']\n"
	       "  -H, --no-header                 Omit header in output\n"
	       "  -d, --seed=SEED                 Optional 64-bit seed for SplitMix64\n"
	       "  -g, --gradient=ARGS             Cluster items with 1D gradient noise instead\n"
	       "                                  of plain SplitMix64 hashing. ARGS is a list\n"
	       "                                  of 'key=value' pairs separated by ':',\n"
	       "                                  any of:\n"
	       "                                    base_freq=N   base cells per day [default: 1.0]\n"
	       "                                    warp_freq=N   warp cells per day [default: 0.75]\n"
	       "                                    warp_amp=N    warp offset, base cells [default: 0.8]\n"
	       "                                    gain=N        output spread [default: 2.0]\n"
	       "                                  e.g. 'base_freq=1.0:warp_freq=0.75:warp_amp=0.8:gain=2.0'\n"
	       "                                  'default' for default values, e.g. --gradient=default\n"
	       "  -h, --help                      Display this help message and exit\n"
	       "  -V, --version                   Output version information and exit\n",
	       progname);
}

int parse_human_date(const char *date_str, const char *format_str, uint64_t *out_timestamp, int *err) {
	struct tm time_components;

	/* Initialize the structure to zero to avoid undefined behavior */
	size_t struct_size = sizeof(struct tm);
	unsigned char *ptr = (unsigned char *)&time_components;
	for (size_t i = 0; i < struct_size; i++) {
		ptr[i] = 0;
	}

	/* Default daylight savings setting (let the system determine it) */
	time_components.tm_isdst = -1;

	/* Parse the string using the provided format */
	char *next_char = strptime(date_str, format_str, &time_components);

	/* If next_char is NULL, the string did not match the format pattern */
	if (next_char == NULL) {
		*err = CHMX_ERR_NOMATCH;
		return 0;
	}

	/* Convert the local time struct tm into a Unix timestamp (seconds since epoch) */
	time_t epoch_time = mktime(&time_components);
	if (epoch_time == (time_t)-1) {
		*err = CHMX_ERR_EPOCH;
		return 0;
	}

	*out_timestamp = (uint64_t)epoch_time;
	return 1;
}

void set_low_bits(uint8_t *x, uint8_t val) {
	uint8_t mask = CHMX_OFLAG_MASK;
	*x = (*x & ~mask) | (val & mask);
}


/*
 * Parses interval strings such as "2h10m", "1d 12h", "45s", or raw "7800".
 * Sets *err to CHMX_OK on success or CHMX_ERR_INTERVAL on failure.
 * Returns total seconds on success, or 0 on error.
 */
uint64_t parse_interval(const char *str, int *err) {
	const char *p = str;
	uint64_t total = 0;
	int parsed_any = 0;

	if (err == NULL)
		return 0;

	*err = CHMX_OK;

	if (str == NULL) {
		*err = CHMX_ERR_INTERVAL;
		return 0;
	}

	while (*p != '\0') {
		while (isspace((unsigned char)*p))
			p++;

		if (*p == '\0')
			break;

		if (!isdigit((unsigned char)*p)) {
			*err = CHMX_ERR_INTERVAL;
			return 0;
		}

		char *end;
		unsigned long long val = strtoull(p, &end, 10);
		if (end == p) {
			*err = CHMX_ERR_INTERVAL;
			return 0;
		}

		p = end;
		while (isspace((unsigned char)*p))
			p++;

		uint64_t mult = 1ULL;
		if (*p != '\0') {
			switch (*p) {
			case 's': case 'S': mult = 1ULL; p++; break;
			case 'm': case 'M': mult = 60ULL; p++; break;
			case 'h': case 'H': mult = 3600ULL; p++; break;
			case 'd': case 'D': mult = 86400ULL; p++; break;
			case 'w': case 'W': mult = 604800ULL; p++; break;
			default:
				/* unitless values are only permitted as single integers */
				if (parsed_any) {
					*err = CHMX_ERR_INTERVAL;
					return 0;
				}
				mult = 1ULL;
				break;
			}
		}

		/* guard against multiplication and addition overflow */
		if (mult == 0 || val > (UINT64_MAX - total) / mult) {
			*err = CHMX_ERR_INTERVAL;
			return 0;
		}

		total += (uint64_t)val * mult;
		parsed_any = 1;
	}

	if (!parsed_any || total == 0) {
		*err = CHMX_ERR_INTERVAL;
		return 0;
	}

	return total;
}
