#include <stdlib.h>
#include "utils.h"
#include "matrix.h"

double *make_array(int n)
{
    return calloc(n, sizeof(double));       
}

double dot(double *a, double *b, int n)
{
    double sum = 0.0;
    int i;
    for (i = 0; i < n; i++) sum += a[i] * b[i];
    return sum;
}

void normalize(double *v, int n)
{
    double length = my_sqrt(dot(v, v, n));
    int i;
    if (length < 1e-12) return;
    for (i = 0; i < n; i++) v[i] /= length;
}