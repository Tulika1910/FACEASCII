#include <stdio.h>
#include <stdlib.h>
#include "utils.h"
#include "pgm.h"
#include "matrix.h"
#include "jacobi.h"
#include "ascii.h"
#include "eigenfaces.h"


int img_w = 0, img_h = 0;     
int dim = 0;                  
int num_imgs = 0;             
int num_k = 0;                
double *mean = NULL;          
double *faces = NULL;         
double *weights = NULL;       
int *labels = NULL;            

void free_model()
{
    free(mean);
    free(faces);
    free(weights);
    free(labels);
    mean = NULL;
    faces = NULL;
    weights = NULL;
    labels = NULL;
}

int model_width()  { return img_w; }
int model_height() { return img_h; }
int model_k()      { return num_k; }


int train(const char *listfile, int wanted_k)
{
    FILE *f = fopen(listfile, "r");
    if (f == NULL) {
        printf("Error: cannot open list file %s\n", listfile);
        return 0;
    }

    char path[300];
    int label, i, j, k;

    
    num_imgs = 0;
    while (fscanf(f, "%299s %d", path, &label) == 2) num_imgs++;
    if (num_imgs < 2) {
        printf("Error: need at least 2 images in the list\n");
        fclose(f);
        return 0;
    }
    rewind(f);

    labels = malloc(num_imgs * sizeof(int));
    double *A = NULL;
    int loaded = 0;   /* actual number of successfully loaded images */
    for (i = 0; i < num_imgs; i++) {
        int lbl;
        if (fscanf(f, "%299s %d", path, &lbl) != 2) break;
        int w, h;
        unsigned char *pix = load_pgm(path, &w, &h);
        if (pix == NULL) {
            printf("Warning: skipping %s (could not load)\n", path);
            continue;   /* skip bad file, don't abort */
        }
        if (loaded == 0) {
            img_w = w;
            img_h = h;
            dim = w * h;
            /* allocate for up to num_imgs rows; we may use fewer */
            A = malloc(num_imgs * dim * sizeof(double));
            if (A == NULL) {
                printf("Error: out of memory\n");
                free(pix); fclose(f); free_model();
                return 0;
            }
        } else if (w != img_w || h != img_h) {
            printf("Warning: %s has a different size, skipping\n", path);
            free(pix);
            continue;
        }
        labels[loaded] = lbl;
        for (j = 0; j < dim; j++) A[loaded * dim + j] = pix[j];
        free(pix);
        loaded++;
    }
    fclose(f);
    num_imgs = loaded;   /* update to actual count */
    if (num_imgs < 2) {
        printf("Error: fewer than 2 images loaded successfully\n");
        free(A); free_model();
        return 0;
    }

    num_k = wanted_k;
    if (num_k > num_imgs - 1) num_k = num_imgs - 1;
    if (num_k < 1) num_k = 1;

    
    mean = make_array(dim);
    for (i = 0; i < num_imgs; i++)
        for (j = 0; j < dim; j++)
            mean[j] += A[i * dim + j];
    for (j = 0; j < dim; j++) mean[j] /= num_imgs;
    for (i = 0; i < num_imgs; i++)
        for (j = 0; j < dim; j++)
            A[i * dim + j] -= mean[j];

    
    double *L = make_array(num_imgs * num_imgs);
    for (i = 0; i < num_imgs; i++) {
        for (j = i; j < num_imgs; j++) {
            double d = dot(A + i * dim, A + j * dim, dim);
            L[i * num_imgs + j] = d;
            L[j * num_imgs + i] = d;
        }
    }

    
    double *evals = make_array(num_imgs);
    double *V = make_array(num_imgs * num_imgs);
    jacobi(L, num_imgs, evals, V);

    
    int *order = malloc(num_imgs * sizeof(int));
    for (i = 0; i < num_imgs; i++) order[i] = i;
    for (i = 0; i < num_imgs - 1; i++) {
        for (j = i + 1; j < num_imgs; j++) {
            if (evals[order[j]] > evals[order[i]]) {
                int t = order[i];
                order[i] = order[j];
                order[j] = t;
            }
        }
    }

    
    faces = make_array(num_k * dim);
    for (k = 0; k < num_k; k++) {
        int idx = order[k];
        for (i = 0; i < num_imgs; i++) {
            double c = V[i * num_imgs + idx];
            for (j = 0; j < dim; j++)
                faces[k * dim + j] += c * A[i * dim + j];
        }
        normalize(faces + k * dim, dim);
    }

    /* weights (the "recipe") of every training image */
    weights = make_array(num_imgs * num_k);
    for (i = 0; i < num_imgs; i++)
        for (k = 0; k < num_k; k++)
            weights[i * num_k + k] = dot(A + i * dim, faces + k * dim, dim);

    printf("Trained on %d images (%d x %d), kept %d eigenfaces\n",
           num_imgs, img_w, img_h, num_k);
    for (k = 0; k < 5 && k < num_k; k++)
        printf("  eigenvalue %d = %.2f\n", k + 1, evals[order[k]]);

    free(A);
    free(L);
    free(evals);
    free(V);
    free(order);
    return 1;
}

int save_model(const char *file)
{
    FILE *f = fopen(file, "wb");
    if (f == NULL) {
        printf("Error: cannot write %s\n", file);
        return 0;
    }
    fwrite(&img_w, sizeof(int), 1, f);
    fwrite(&img_h, sizeof(int), 1, f);
    fwrite(&num_imgs, sizeof(int), 1, f);
    fwrite(&num_k, sizeof(int), 1, f);
    fwrite(mean, sizeof(double), dim, f);
    fwrite(faces, sizeof(double), num_k * dim, f);
    fwrite(weights, sizeof(double), num_imgs * num_k, f);
    fwrite(labels, sizeof(int), num_imgs, f);
    fclose(f);
    return 1;
}

int load_model(const char *file)
{
    FILE *f = fopen(file, "rb");
    if (f == NULL) {
        printf("Error: cannot open %s. Run the train command first.\n", file);
        return 0;
    }
    if (fread(&img_w, sizeof(int), 1, f) != 1 ||
        fread(&img_h, sizeof(int), 1, f) != 1 ||
        fread(&num_imgs, sizeof(int), 1, f) != 1 ||
        fread(&num_k, sizeof(int), 1, f) != 1 ||
        img_w <= 0 || img_h <= 0 || num_imgs <= 0 || num_k <= 0) {
        printf("Error: %s is not a valid model file\n", file);
        fclose(f);
        return 0;
    }
    dim = img_w * img_h;
    mean = make_array(dim);
    faces = make_array(num_k * dim);
    weights = make_array(num_imgs * num_k);
    labels = malloc(num_imgs * sizeof(int));

    int ok = 1;
    if (fread(mean, sizeof(double), dim, f) != dim) ok = 0;
    if (fread(faces, sizeof(double), num_k * dim, f) != num_k * dim) ok = 0;
    if (fread(weights, sizeof(double), num_imgs * num_k, f) != num_imgs * num_k) ok = 0;
    if (fread(labels, sizeof(int), num_imgs, f) != num_imgs) ok = 0;
    fclose(f);

    if (!ok) {
        printf("Error: model file is damaged\n");
        free_model();
        return 0;
    }
    return 1;
}

void project(unsigned char *pix, double *w_out)
{
    int k, j;
    for (k = 0; k < num_k; k++) {
        double sum = 0.0;
        for (j = 0; j < dim; j++)
            sum += (pix[j] - mean[j]) * faces[k * dim + j];
        w_out[k] = sum;
    }
}


void reconstruct(double *w, double *out, int use_k)
{
    int k, j;
    if (use_k > num_k) use_k = num_k;
    for (j = 0; j < dim; j++) out[j] = mean[j];
    for (k = 0; k < use_k; k++)
        for (j = 0; j < dim; j++)
            out[j] += w[k] * faces[k * dim + j];
}


int recognize(unsigned char *pix, int use_k, double *dist)
{
    int i, k;
    if (use_k > num_k) use_k = num_k;

    double *w = make_array(num_k);
    project(pix, w);

    int best = 0;
    double best_d2 = -1.0;
    for (i = 0; i < num_imgs; i++) {
        double d2 = 0.0;
        for (k = 0; k < use_k; k++) {
            double diff = w[k] - weights[i * num_k + k];
            d2 += diff * diff;
        }
        if (best_d2 < 0 || d2 < best_d2) {
            best_d2 = d2;
            best = i;
        }
    }
    free(w);
    *dist = my_sqrt(best_d2);
    return labels[best];
}

void show_mean(int bw)
{
    show_vector(mean, img_w, img_h, bw);
}

void show_eigenface(int index, int bw)
{
    if (index < 0 || index >= num_k) {
        printf("Error: eigenface number must be 0 to %d\n", num_k - 1);
        return;
    }
    show_vector(faces + index * dim, img_w, img_h, bw);
}