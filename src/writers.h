#ifndef WRITERS_H
#define WRITERS_H

#include <stdio.h>
#include <stdint.h>

void chmx_write_html_top(FILE *fp);
void chmx_write_header(FILE *fp, uint8_t flags);
void chmx_write_html_middle(FILE *fp);
void chmx_write_mix(FILE *fp, uint8_t flags, int i, const char *output_buffer, const char *name);
void chmx_write_html_end(FILE *fp);
void chmx_write_end(FILE *fp, uint8_t flags);

#endif /* WRITERS_H */

