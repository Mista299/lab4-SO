#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>

typedef struct {
    long long *arr;
    int n;
} FibArgs;

static void *compute_fibonacci(void *arg) {
    FibArgs *a = (FibArgs *)arg;
    long long *arr = a->arr;
    int n = a->n;

    if (n >= 1) arr[0] = 0;
    if (n >= 2) arr[1] = 1;
    for (int i = 2; i < n; i++)
        arr[i] = arr[i - 1] + arr[i - 2];

    pthread_exit(NULL);
}

int main(int argc, char *argv[]) {
    if (argc != 2) {
        fprintf(stderr, "Uso: %s <N>\n", argv[0]);
        return 1;
    }

    int n = atoi(argv[1]);
    if (n <= 0) {
        fprintf(stderr, "N debe ser mayor que 0\n");
        return 1;
    }

    long long *arr = malloc(n * sizeof(long long));
    if (!arr) {
        fprintf(stderr, "Error al asignar memoria\n");
        return 1;
    }

    FibArgs args = { arr, n };
    pthread_t worker;
    pthread_create(&worker, NULL, compute_fibonacci, &args);
    pthread_join(worker, NULL);

    for (int i = 0; i < n; i++)
        printf("F(%d) = %lld\n", i, arr[i]);

    free(arr);
    return 0;
}
