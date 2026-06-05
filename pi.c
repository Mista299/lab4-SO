#include <stdio.h>
#include <math.h>
#include <stdlib.h>
#include <time.h>

static double f(double x) {
    return 4.0 / (1.0 + x * x);
}

double CalcPi(int n) {
    const double fH = 1.0 / (double)n;
    double fSum = 0.0;
    double fX;
    int i;

    for (i = 0; i < n; i++) {
        fX = fH * ((double)i + 0.5);
        fSum += f(fX);
    }
    return fH * fSum;
}

int main(int argc, char *argv[]) {
    int n = 2000000000;
    if (argc > 1)
        n = atoi(argv[1]);

    struct timespec t_start, t_end;
    clock_gettime(CLOCK_MONOTONIC, &t_start);
    double pi = CalcPi(n);
    clock_gettime(CLOCK_MONOTONIC, &t_end);

    double elapsed = (t_end.tv_sec - t_start.tv_sec)
                   + (t_end.tv_nsec - t_start.tv_nsec) / 1e9;

    printf("pi = %.15f\n", pi);
    printf("n  = %d\n", n);
    printf("Ts = %.6f s\n", elapsed);
    return 0;
}
