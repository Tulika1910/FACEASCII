#include <stdio.h>
#include <stdlib.h>
#include "utils.h"
#include "ascii.h"

unsigned char *downsample(unsigned char *pix, int w, int h, int bw, int *cols, int *rows)
{
    if (bw < 1) return NULL;
    int bh = 2 * bw;             
    *cols = w / bw;
    *rows = h / bh;
    if (*cols < 1 || *rows < 1) return NULL;

    unsigned char *grid = malloc((*cols) * (*rows));
    if (grid == NULL) return NULL;

    int r, c, x, y;
    for (r = 0; r < *rows; r++) {
        for (c = 0; c < *cols; c++) {
            long sum = 0;
            for (y = 0; y < bh; y++)
                for (x = 0; x < bw; x++)
                    sum += pix[(r * bh + y) * w + (c * bw + x)];
            grid[r * (*cols) + c] = sum / (bw * bh);     /* block average */
        }
    }
    return grid;
}

void print_ascii(unsigned char *grid, int cols, int rows, FILE *out)
{
    const char *ramp = "@%#*+=-:. ";       /* darkest ... lightest */
    int len = my_strlen(ramp);
    int r, c;
    for (r = 0; r < rows; r++) {
        for (c = 0; c < cols; c++) {
            int index = grid[r * cols + c] * (len - 1) / 255;
            fputc(ramp[index], out);
        }
        fputc('\n', out);
    }
}

void show_image(unsigned char *pix, int w, int h, int bw)
{
    int cols, rows;
    unsigned char *grid = downsample(pix, w, h, bw, &cols, &rows);
    if (grid == NULL) {
        printf("Error: block size %d is too large for this image\n", bw);
        return;
    }
    print_ascii(grid, cols, rows, stdout);
    free(grid);
}

void show_vector(double *v, int w, int h, int bw)
{
    int n = w * h, i;
    unsigned char *tmp = malloc(n);
    if (tmp == NULL) return;

    double mn = v[0], mx = v[0];
    for (i = 1; i < n; i++) {
        if (v[i] < mn) mn = v[i];
        if (v[i] > mx) mx = v[i];
    }
    double range = mx - mn;
    if (range < 1e-12) range = 1.0;

    for (i = 0; i < n; i++)
        tmp[i] = (unsigned char)((v[i] - mn) * 255.0 / range);

    show_image(tmp, w, h, bw);
    free(tmp);
}