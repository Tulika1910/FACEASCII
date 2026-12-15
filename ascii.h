#include <stdio.h>

unsigned char *downsample(unsigned char *pix, int w, int h, int bw, int *cols, int *rows);
void print_ascii(unsigned char *grid, int cols, int rows, FILE *out);
void show_image(unsigned char *pix, int w, int h, int bw);
void show_vector(double *v, int w, int h, int bw);