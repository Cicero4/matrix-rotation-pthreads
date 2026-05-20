#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <time.h>

int main(int argc, char *argv[]) {
    int N, i, j;
    FILE *fp;

    if (argc != 3) {
        fprintf(stderr, "Uso: %s <N> <ArquivoSaida>\n", argv[0]);
        return EXIT_FAILURE;
    }

    N  = atoi(argv[1]);
    fp = fopen(argv[2], "w");
    if (fp == NULL) {
        fprintf(stderr, "Erro: nao foi possivel criar '%s'.\n", argv[2]);
        return EXIT_FAILURE;
    }

    srand((unsigned int) time(NULL));

    for (i = 0; i < N; i++) {
        for (j = 0; j < N; j++) {
            int val = (rand() % 19999) - 9999;
            if (j > 0) fprintf(fp, " ");
            fprintf(fp, "%d", val);
        }
        fprintf(fp, "\n");
    }

    fclose(fp);
    printf("Matriz %dx%d gerada em '%s'.\n", N, N, argv[2]);
    return EXIT_SUCCESS;
}