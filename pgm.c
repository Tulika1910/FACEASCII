#include <stdio.h>
#include <stdlib.h>
#include "pgm.h"

int read_num(FILE *fp, int*val) {
   int c = fgetc(fp);
    while (c != EOF) {
        if (c == '#') {
            while (c != '\n' && c != EOF) c = fgetc(fp);
        } else if (c == ' ' || c == '\t' || c == '\n' || c == '\r') {
            c = fgetc(fp);
        } else {
            break;
        }
    }
    if (c < '0' || c > '9') return 0;       

    int v = 0;
    while (c >= '0' && c <= '9') {
        v = v * 10 + (c - '0');
        c = fgetc(fp);
    }
    *val = v;
    return 1;
}
unsigned char *load_pgm(const char *path, int *width, int *height)
{
    FILE *f = fopen(path, "rb");
    if (f == NULL) {
        printf("Error: cannot open %s\n", path);
        return NULL;
    }

    int m1 = fgetc(f);
    int m2 = fgetc(f);
    if (m1 != 'P' || (m2 != '2' && m2 != '5')) {
        printf("Error: %s is not a P2/P5 PGM file\n", path);
        fclose(f);
        return NULL;
    }

    int w, h, maxval;
    if (!read_num(f, &w) || !read_num(f, &h) || !read_num(f, &maxval)) {
        printf("Error: bad header in %s\n", path);
        fclose(f);
        return NULL;
    }
    if (w <= 0 || h <= 0 || maxval <= 0 || maxval > 255) {
        printf("Error: unsupported size or max value in %s\n", path);
        fclose(f);
        return NULL;
    }

    int n = w * h;
    unsigned char *pix = malloc(n);
    if (pix == NULL) {
        printf("Error: out of memory\n");
        fclose(f);
        return NULL;
    }

    int ok = 1;
    if (m2 == '5') {                         /* binary format */
        if (fread(pix, 1, n, f) != n) ok = 0;
    } else {                                 /* text format */
        int i;
        for (i = 0; i < n; i++) {
            int v;
            if (!read_num(f, &v)) { ok = 0; break; }
            pix[i] = v * 255 / maxval;
        }
    }
    fclose(f);

    if (!ok) {
        printf("Error: %s has too little pixel data\n", path);
        free(pix);
        return NULL;
    }
    *width = w;
    *height = h;
    return pix;
}

