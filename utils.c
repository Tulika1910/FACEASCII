#include <stdio.h>
#include <stdlib.h>
#include "utils.h"

double my_fabs(double x) {
    return x < 0 ? -x : x;
}

double my_sqrt(double x) {
    if (x < 0) {
        fprintf(stderr, "Error: sqrt of negative number\n");
        exit(EXIT_FAILURE);
    }
    if (x == 0.0) return 0.0;
    double guess = x / 2.0;
    if (guess < 1e-15) guess = 1e-15;
    double epsilon = 1e-10;
    while (my_fabs(guess * guess - x) >= epsilon) {
        guess = (guess + x / guess) / 2.0;
    }
    return guess;
}

int my_strlen(const char *s) {
    int len = 0;
    while (s[len] != '\0') {
        len++;
    }
    return len;
}

int my_strcmp(const char *a, const char *b) {
    while (*a && (*a == *b)) {
        a++;
        b++;
    }
    return *(const unsigned char *)a - *(const unsigned char *)b;
}
