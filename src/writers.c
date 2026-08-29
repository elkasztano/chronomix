#include <stdio.h>
#include <stdint.h>
#include "chronobits.h"
#include "writers.h"

void chmx_write_html_top(FILE *fp) {
	/* Concatenate adjacent string literals across line breaks */
	fputs("<style>\n"
	      "\t.timix-timeline { border-collapse: collapse; width: 100%; }\n"
	      "\t.timix-timeline th, .timix-timeline td { "
	      "border-bottom: 1px solid #dddddd; padding: 8px; "
	      "text-align: left; }\n"
	      "\t.timix-timeline tr:nth-child(even) { "
	      "background-color: #f2f2f2; }\n"
	      "</style>\n"
	      "<table class=\"timix-timeline\">\n"
	      "\t<thead>\n", fp);
}

void chmx_write_mix(FILE *fp, uint8_t flags, int i,
		    const char *output_buffer,
		    const char *name) {
	switch (flags & CHMX_OFLAG_MASK) {
	case CHMX_OFLAG_HTML:
		fprintf(fp,
			"\t\t<tr><td>%d</td><td>%s</td>"
			"<td>%s</td></tr>\n",
			i + 1, output_buffer, name);
		break;
	case CHMX_OFLAG_TEXT:
		fprintf(fp, "%3d %s %s\n",
			i + 1, output_buffer, name);
		break;
	case CHMX_OFLAG_VERB:
		fprintf(fp,
			"Iteration: %03d, Timestamp: %s, "
			"Entity: %s\n",
			i + 1, output_buffer, name);
		break;
	case CHMX_OFLAG_TSV:
		fprintf(fp, "%03d\t%s\t%s\n",
			i + 1, output_buffer, name);
		break;
	}
}

void chmx_write_header(FILE *fp, uint8_t flags) {
	switch (flags & CHMX_OFLAG_MASK) {
	case CHMX_OFLAG_TEXT:
		fputs("------\n", fp);
		break;
	case CHMX_OFLAG_HTML:
		fputs("\t\t<tr><th>Iteration</th><th>Date</th>"
				"<th>Entity</th></tr>\n", fp);
		break;
	case CHMX_OFLAG_VERB:
		fputs("--- starting timeline ---\n", fp);
		break;
	case CHMX_OFLAG_TSV:
		fputs("id\ttimestamp\tentity\n", fp);
		break;
	}
}

void chmx_write_html_middle(FILE *fp) {
	fputs("\t</thead>\n\t<tbody>\n", fp);
}

void chmx_write_html_end(FILE *fp) {
	fputs("\t</tbody>\n</table>\n", fp);
}

void chmx_write_end(FILE *fp, uint8_t flags) {
	switch (flags & CHMX_OFLAG_MASK) {
	case CHMX_OFLAG_TEXT:
		fputs("------\n", fp);
		break;
	case CHMX_OFLAG_VERB:
		fputs("--- end of timeline ---\n", fp);
		break;
	}
}
