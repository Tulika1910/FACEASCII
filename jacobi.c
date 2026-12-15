#include <stdio.h>
#include <math.h>
#include "jacobi.h"

/*
 * Classic Jacobi eigenvalue algorithm for a symmetric matrix.
 * Uses <math.h> sqrt/fabs for the rotation arithmetic (performance).
 */
void jacobi(double *a, int n, double *evals, double *v)
{
    int i, j, k, p, q, sweep;

    /* initialise V to identity */
    for (i = 0; i < n; i++)
        for (j = 0; j < n; j++)
            v[i * n + j] = (i == j) ? 1.0 : 0.0;

    for (sweep = 0; sweep < 50; sweep++) {
        /* convergence check: off-diagonal Frobenius norm */
        double off = 0.0, total = 0.0;
        for (i = 0; i < n; i++)
            for (j = 0; j < n; j++) {
                total += a[i * n + j] * a[i * n + j];
                if (i < j) off += a[i * n + j] * a[i * n + j];
            }
        fprintf(stderr, "  Jacobi sweep %d: off/total = %.3e\n",
                sweep + 1, (total > 0) ? off / total : 0.0);
        if (off <= 1e-20 * total) break;

        for (p = 0; p < n - 1; p++) {
            for (q = p + 1; q < n; q++) {
                double apq = a[p * n + q];
                if (fabs(apq) < 1e-12) continue;

                double app = a[p * n + p];
                double aqq = a[q * n + q];
                double theta = (aqq - app) / (2.0 * apq);
                double t = 1.0 / (fabs(theta) + sqrt(theta * theta + 1.0));
                if (theta < 0) t = -t;
                double c = 1.0 / sqrt(t * t + 1.0);
                double s = t * c;

                a[p * n + p] = app - t * apq;
                a[q * n + q] = aqq + t * apq;
                a[p * n + q] = 0.0;
                a[q * n + p] = 0.0;

                for (k = 0; k < n; k++) {
                    if (k == p || k == q) continue;
                    double akp = a[k * n + p];
                    double akq = a[k * n + q];
                    a[k * n + p] = c * akp - s * akq;
                    a[p * n + k] = a[k * n + p];
                    a[k * n + q] = s * akp + c * akq;
                    a[q * n + k] = a[k * n + q];
                }
                for (k = 0; k < n; k++) {
                    double vkp = v[k * n + p];
                    double vkq = v[k * n + q];
                    v[k * n + p] = c * vkp - s * vkq;
                    v[k * n + q] = s * vkp + c * vkq;
                }
            }
        }
    }
    for (i = 0; i < n; i++) evals[i] = a[i * n + i];
}
