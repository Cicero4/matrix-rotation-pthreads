/**
 * rotacionaMat.c
 *
 * Programa para rotacionar uma matriz N x N em 90 graus no sentido horario,
 * utilizando multiplas threads POSIX (pthreads).
 *
 * Disciplina: TT304 - Sistemas Operacionais
 * Prof. Andre Leon S. Gradvohl, Dr.
 *
 * Uso:
 *   ./rotacionaMat <N> <T> <ArquivoEntrada> <ArquivoSaida>
 *
 * Onde:
 *   N              - Dimensao da matriz (N x N)
 *   T              - Numero de threads de processamento
 *   ArquivoEntrada - Arquivo com a matriz original (formato: linha por linha)
 *   ArquivoSaida   - Arquivo de saida com a matriz rotacionada (extensao .rot)
 *
 * Regra de rotacao 90 graus horario:
 *   resultado[j][N-1-i] = original[i][j]
 *   Equivalente a: resultado[i][j] = original[N-1-j][i]
 */

/* Necessario para clock_gettime e CLOCK_MONOTONIC com -std=c99 */
#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <time.h>

/* =========================================================
 * Estruturas de dados
 * ========================================================= */

/**
 * Argumentos passados para cada thread de rotacao.
 * Cada thread recebe o intervalo de linhas que deve processar
 * na matriz de saida (resultado).
 */
typedef struct {
    int  id;           /* Identificador do thread (0-based)        */
    int  N;            /* Dimensao da matriz (N x N)               */
    int  linhaInicio;  /* Primeira linha da matriz resultado a tratar (inclusivo) */
    int  linhaFim;     /* Ultima linha da matriz resultado a tratar (exclusivo)   */
    int **original;    /* Ponteiro para a matriz original           */
    int **resultado;   /* Ponteiro para a matriz rotacionada        */
    double tempo;      /* Tempo de execucao medido dentro do thread */
} ArgThread;

/* =========================================================
 * Funcoes auxiliares
 * ========================================================= */

/**
 * Aloca uma matriz N x N de inteiros em uma unica etapa de alocacao,
 * conforme exigido pelo professor.
 *
 * A estrategia utilizada aloca primeiro um bloco contiguo de N*N inteiros
 * e depois cria um vetor de N ponteiros apontando para cada linha desse bloco.
 * Isso garante que toda a memoria seja alocada em um unico malloc principal.
 *
 * @param N Dimensao da matriz
 * @return  Ponteiro para matriz alocada, ou NULL em caso de erro
 */
int **alocaMatriz(int N) {
    int i;
    /* Aloca o bloco de ponteiros de linha e o bloco de dados em um unico malloc */
    int **mat = (int **) malloc(N * sizeof(int *) + (size_t)N * N * sizeof(int));
    if (mat == NULL) {
        fprintf(stderr, "Erro: nao foi possivel alocar matriz %dx%d.\n", N, N);
        return NULL;
    }
    /* Aponta cada linha para a posicao correta no bloco de dados,
     * que começa imediatamente apos o vetor de ponteiros */
    int *dados = (int *)(mat + N);
    for (i = 0; i < N; i++) {
        mat[i] = dados + i * N;
    }
    return mat;
}

/**
 * Le a matriz de um arquivo texto no formato linha por coluna.
 *
 * @param nomeArquivo Caminho do arquivo de entrada
 * @param mat         Matriz ja alocada onde os valores serao armazenados
 * @param N           Dimensao da matriz
 * @return 0 em sucesso, -1 em erro
 */
int leMatriz(const char *nomeArquivo, int **mat, int N) {
    int i, j;
    FILE *fp = fopen(nomeArquivo, "r");
    if (fp == NULL) {
        fprintf(stderr, "Erro: nao foi possivel abrir o arquivo de entrada '%s'.\n", nomeArquivo);
        return -1;
    }
    for (i = 0; i < N; i++) {
        for (j = 0; j < N; j++) {
            if (fscanf(fp, "%d", &mat[i][j]) != 1) {
                fprintf(stderr, "Erro: falha ao ler elemento [%d][%d] do arquivo '%s'.\n",
                        i, j, nomeArquivo);
                fclose(fp);
                return -1;
            }
        }
    }
    fclose(fp);
    return 0;
}

/**
 * Grava a matriz rotacionada em um arquivo texto no formato linha por coluna.
 *
 * @param nomeArquivo Caminho do arquivo de saida
 * @param mat         Matriz rotacionada
 * @param N           Dimensao da matriz
 * @return 0 em sucesso, -1 em erro
 */
int gravaMatriz(const char *nomeArquivo, int **mat, int N) {
    int i, j;
    FILE *fp = fopen(nomeArquivo, "w");
    if (fp == NULL) {
        fprintf(stderr, "Erro: nao foi possivel criar o arquivo de saida '%s'.\n", nomeArquivo);
        return -1;
    }
    for (i = 0; i < N; i++) {
        for (j = 0; j < N; j++) {
            if (j > 0) fprintf(fp, " ");
            fprintf(fp, "%d", mat[i][j]);
        }
        fprintf(fp, "\n");
    }
    fclose(fp);
    return 0;
}

/**
 * Calcula a diferenca de tempo entre dois timespec em segundos.
 *
 * @param inicio Instante inicial
 * @param fim    Instante final
 * @return Diferenca em segundos (double)
 */
double diffTempo(struct timespec inicio, struct timespec fim) {
    double seg = (double)(fim.tv_sec  - inicio.tv_sec);
    seg       += (double)(fim.tv_nsec - inicio.tv_nsec) / 1.0e9;
    return seg;
}

/* =========================================================
 * Funcao executada por cada thread
 * ========================================================= */

/**
 * Funcao principal de cada thread de rotacao.
 *
 * Cada thread e responsavel por preencher um subconjunto de linhas
 * da matriz resultado. A regra de rotacao 90 graus horario e:
 *
 *   resultado[i][j] = original[N-1-j][i]
 *
 * O thread mede seu proprio tempo de execucao internamente.
 *
 * @param arg Ponteiro para ArgThread com os parametros do thread
 * @return NULL
 */
void *rotacionaFatia(void *arg) {
    int i, j;
    struct timespec inicio, fim;
    ArgThread *dados = (ArgThread *) arg;

    /* Marca o inicio do processamento deste thread */
    clock_gettime(CLOCK_MONOTONIC, &inicio);

    /* Rotaciona as linhas atribuidas a este thread */
    for (i = dados->linhaInicio; i < dados->linhaFim; i++) {
        for (j = 0; j < dados->N; j++) {
            /* Regra: resultado[i][j] = original[N-1-j][i] */
            dados->resultado[i][j] = dados->original[dados->N - 1 - j][i];
        }
    }

    /* Marca o fim do processamento e calcula o tempo */
    clock_gettime(CLOCK_MONOTONIC, &fim);
    dados->tempo = diffTempo(inicio, fim);

    return NULL;
}

/* =========================================================
 * Funcao principal
 * ========================================================= */

int main(int argc, char *argv[]) {
    int N, T, i;
    char *nomeEntrada, *nomeSaida;
    int **matOriginal  = NULL;
    int **matResultado = NULL;
    pthread_t  *threads = NULL;
    ArgThread  *args    = NULL;
    struct timespec inicioTotal, fimTotal;
    double tempoTotal;

    /* --- Verificacao dos argumentos de linha de comando --- */
    if (argc != 5) {
        fprintf(stderr, "Uso: %s <N> <T> <ArquivoEntrada> <ArquivoSaida>\n", argv[0]);
        fprintf(stderr, "  N              - Dimensao da matriz N x N\n");
        fprintf(stderr, "  T              - Numero de threads\n");
        fprintf(stderr, "  ArquivoEntrada - Arquivo com a matriz original\n");
        fprintf(stderr, "  ArquivoSaida   - Arquivo de saida (.rot)\n");
        return EXIT_FAILURE;
    }

    N           = atoi(argv[1]);
    T           = atoi(argv[2]);
    nomeEntrada = argv[3];
    nomeSaida   = argv[4];

    if (N <= 0) {
        fprintf(stderr, "Erro: N deve ser um inteiro positivo.\n");
        return EXIT_FAILURE;
    }
    if (T <= 0) {
        fprintf(stderr, "Erro: T deve ser um inteiro positivo.\n");
        return EXIT_FAILURE;
    }
    /* Garante que T nao seja maior que N (cada linha precisa de pelo menos 1 thread) */
    if (T > N) {
        fprintf(stderr, "Aviso: T (%d) maior que N (%d). Ajustando T = N.\n", T, N);
        T = N;
    }

    /* --- Alocacao das matrizes (unica etapa, conforme requisito) --- */
    matOriginal = alocaMatriz(N);
    if (matOriginal == NULL) return EXIT_FAILURE;

    matResultado = alocaMatriz(N);
    if (matResultado == NULL) {
        free(matOriginal);
        return EXIT_FAILURE;
    }

    /* --- Leitura do arquivo de entrada (tempo de I/O nao e contabilizado) --- */
    if (leMatriz(nomeEntrada, matOriginal, N) != 0) {
        free(matOriginal);
        free(matResultado);
        return EXIT_FAILURE;
    }

    /* --- Alocacao dos vetores de threads e argumentos --- */
    threads = (pthread_t *) malloc(T * sizeof(pthread_t));
    args    = (ArgThread *) malloc(T * sizeof(ArgThread));
    if (threads == NULL || args == NULL) {
        fprintf(stderr, "Erro: nao foi possivel alocar estruturas de threads.\n");
        free(threads);
        free(args);
        free(matOriginal);
        free(matResultado);
        return EXIT_FAILURE;
    }

    /* --- Distribuicao das linhas entre os threads ---
     * As N linhas da matriz resultado sao divididas igualmente entre T threads.
     * Se N nao for divisivel por T, as linhas restantes sao distribuidas
     * uma a uma nos primeiros (N % T) threads.
     */
    int linhasPorThread = N / T;
    int resto           = N % T;
    int linhaAtual      = 0;

    /* --- Marca o inicio do tempo total (antes de criar os threads) --- */
    clock_gettime(CLOCK_MONOTONIC, &inicioTotal);

    for (i = 0; i < T; i++) {
        args[i].id          = i;
        args[i].N           = N;
        args[i].original    = matOriginal;
        args[i].resultado   = matResultado;
        args[i].tempo       = 0.0;
        args[i].linhaInicio = linhaAtual;
        /* Os primeiros 'resto' threads recebem uma linha extra */
        args[i].linhaFim    = linhaAtual + linhasPorThread + (i < resto ? 1 : 0);
        linhaAtual          = args[i].linhaFim;

        if (pthread_create(&threads[i], NULL, rotacionaFatia, &args[i]) != 0) {
            fprintf(stderr, "Erro: nao foi possivel criar o thread %d.\n", i);
            free(threads);
            free(args);
            free(matOriginal);
            free(matResultado);
            return EXIT_FAILURE;
        }
    }

    /* --- Aguarda todos os threads terminarem --- */
    for (i = 0; i < T; i++) {
        pthread_join(threads[i], NULL);
    }

    /* --- Marca o fim do tempo total (apos todos os threads finalizarem) --- */
    clock_gettime(CLOCK_MONOTONIC, &fimTotal);
    tempoTotal = diffTempo(inicioTotal, fimTotal);

    /* --- Exibe os tempos de execucao de cada thread e o tempo total --- */
    for (i = 0; i < T; i++) {
        printf("Tempo de execucao do Thread %d: %.3f segundos.\n", i, args[i].tempo);
    }
    printf("Tempo total de execucao: %.3f segundos.\n", tempoTotal);

    /* --- Gravacao do arquivo de saida (tempo de I/O nao e contabilizado) --- */
    if (gravaMatriz(nomeSaida, matResultado, N) != 0) {
        free(threads);
        free(args);
        free(matOriginal);
        free(matResultado);
        return EXIT_FAILURE;
    }

    /* --- Liberacao de memoria --- */
    free(threads);
    free(args);
    free(matOriginal);   /* Libera o bloco unico alocado por alocaMatriz */
    free(matResultado);

    return EXIT_SUCCESS;
}
