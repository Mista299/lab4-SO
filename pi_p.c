#include <stdio.h>
#include <math.h>
#include <stdlib.h>
#include <time.h>
#include <pthread.h>

typedef struct {
    long start;
    long end;
    long n;
} ThreadArgs;

static double f(double x) {
    return 4.0 / (1.0 + x * x);
}

static void *thread_calc(void *arg) {
    ThreadArgs *a = (ThreadArgs *)arg;
    double fH = 1.0 / (double)a->n;
    double fSum = 0.0;
    long i;

    for (i = a->start; i < a->end; i++) {
        double fX = fH * ((double)i + 0.5);
        fSum += f(fX);
    }

    double *result = malloc(sizeof(double));
    *result = fSum;
    pthread_exit(result);
}

int main(int argc, char *argv[]) {
    if (argc < 3) {
        fprintf(stderr, "Uso: %s <n> <T>\n", argv[0]);
        return 1;
    }

    long n = atol(argv[1]);
    int T  = atoi(argv[2]);

    pthread_t  *threads = malloc(T * sizeof(pthread_t));
    ThreadArgs *args    = malloc(T * sizeof(ThreadArgs));

    long chunk = n / T;

    struct timespec t_start, t_end;
    clock_gettime(CLOCK_MONOTONIC, &t_start);

    for (int i = 0; i < T; i++) {
        args[i].n     = n;
        args[i].start = (long)i * chunk;
        args[i].end   = (i == T - 1) ? n : (long)(i + 1) * chunk;
        pthread_create(&threads[i], NULL, thread_calc, &args[i]);
    }

    double fH    = 1.0 / (double)n;
    double total = 0.0;

    for (int i = 0; i < T; i++) {
        double *partial;
        pthread_join(threads[i], (void **)&partial);
        total += *partial;
        free(partial);
    }

    clock_gettime(CLOCK_MONOTONIC, &t_end);

    double pi = fH * total;
    double elapsed = (t_end.tv_sec - t_start.tv_sec)
                   + (t_end.tv_nsec - t_start.tv_nsec) / 1e9;

    printf("pi = %.15f\n", pi);
    printf("n  = %ld  T = %d\n", n, T);
    printf("Tp = %.6f s\n", elapsed);

    free(threads);
    free(args);
    return 0;
}
