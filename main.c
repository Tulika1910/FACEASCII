#include <stdio.h>
#include <stdlib.h>
#include "utils.h"
#include "pgm.h"
#include "ascii.h"
#include "matrix.h"
#include "eigenfaces.h"

void usage()
{
    printf("Usage:\n");
    printf("  ./faceascii ascii <image.pgm> [blocksize]\n");
    printf("  ./faceascii train <list.txt> <K>\n");
    printf("  ./faceascii mean [blocksize]\n");
    printf("  ./faceascii eigenface <number> [blocksize]\n");
    printf("  ./faceascii reconstruct <image.pgm> <K>\n");
    printf("  ./faceascii recognize <image.pgm>\n");
    printf("  ./faceascii test <test_list.txt>\n");
}

void do_ascii(char *file, int bw)
{
    int w, h;
    unsigned char *pix = load_pgm(file, &w, &h);
    if (pix == NULL) return;
    show_image(pix, w, h, bw);
    free(pix);
}

void do_train(char *list, int k)
{
    if (train(list, k)) {
        if (save_model("model.bin")) printf("Model saved to model.bin\n");
    }
    free_model();
}

void do_mean(int bw)
{
    if (!load_model("model.bin")) return;
    show_mean(bw);
    free_model();
}

void do_eigenface(int number, int bw)
{
    if (!load_model("model.bin")) return;
    show_eigenface(number, bw);
    free_model();
}

void do_reconstruct(char *file, int use_k)
{
    if (!load_model("model.bin")) return;

    int w, h;
    unsigned char *pix = load_pgm(file, &w, &h);
    if (pix == NULL) { free_model(); return; }
    if (w != model_width() || h != model_height()) {
        printf("Error: image size does not match the trained images\n");
        free(pix);
        free_model();
        return;
    }

    double *weights_out = make_array(model_k());
    double *rebuilt = make_array(w * h);
    project(pix, weights_out);
    reconstruct(weights_out, rebuilt, use_k);

    printf("Original:\n");
    show_image(pix, w, h, 1);
    printf("\nRebuilt with %d eigenfaces:\n", use_k);
    show_vector(rebuilt, w, h, 1);

    free(weights_out);
    free(rebuilt);
    free(pix);
    free_model();
}

void do_recognize(char *file)
{
    double threshold = 4000.0;       

    if (!load_model("model.bin")) return;

    int w, h;
    unsigned char *pix = load_pgm(file, &w, &h);
    if (pix == NULL) { free_model(); return; }
    if (w != model_width() || h != model_height()) {
        printf("Error: image size does not match the trained images\n");
        free(pix);
        free_model();
        return;
    }

    double dist;
    int who = recognize(pix, model_k(), &dist);
    if (dist > threshold)
        printf("Unknown person (closest distance %.2f)\n", dist);
    else
        printf("Recognized as person %d (distance %.2f)\n", who, dist);

    free(pix);
    free_model();
}


void do_test(char *listfile)
{
    if (!load_model("model.bin")) return;

    int ks[4] = {5, 10, 20, 40};
    int t;
    for (t = 0; t < 4; t++) {
        int use_k = ks[t];
        if (use_k > model_k()) continue;

        FILE *f = fopen(listfile, "r");
        if (f == NULL) {
            printf("Error: cannot open %s\n", listfile);
            break;
        }
        char path[300];
        int label, total = 0, correct = 0;
        while (fscanf(f, "%299s %d", path, &label) == 2) {
            int w, h;
            unsigned char *pix = load_pgm(path, &w, &h);
            if (pix == NULL) continue;
            if (w == model_width() && h == model_height()) {
                double dist;
                int guess = recognize(pix, use_k, &dist);
                total++;
                if (guess == label) correct++;
            }
            free(pix);
        }
        fclose(f);
        if (total > 0)
            printf("K = %2d : %d / %d correct (%.1f%%)\n",
                   use_k, correct, total, 100.0 * correct / total);
    }
    free_model();
}

int main(int argc, char *argv[])
{
    if (argc < 2) {
        usage();
        return 1;
    }

    if (my_strcmp(argv[1], "ascii") == 0 && argc >= 3) {
        int bw = 2;
        if (argc >= 4) bw = atoi(argv[3]);
        do_ascii(argv[2], bw);
    }
    else if (my_strcmp(argv[1], "train") == 0 && argc >= 4) {
        do_train(argv[2], atoi(argv[3]));
    }
    else if (my_strcmp(argv[1], "mean") == 0) {
        int bw = 1;
        if (argc >= 3) bw = atoi(argv[2]);
        do_mean(bw);
    }
    else if (my_strcmp(argv[1], "eigenface") == 0 && argc >= 3) {
        int bw = 1;
        if (argc >= 4) bw = atoi(argv[3]);
        do_eigenface(atoi(argv[2]), bw);
    }
    else if (my_strcmp(argv[1], "reconstruct") == 0 && argc >= 4) {
        do_reconstruct(argv[2], atoi(argv[3]));
    }
    else if (my_strcmp(argv[1], "recognize") == 0 && argc >= 3) {
        do_recognize(argv[2]);
    }
    else if (my_strcmp(argv[1], "test") == 0 && argc >= 3) {
        do_test(argv[2]);
    }
    else {
        usage();
        return 1;
    }
    return 0;
}