#ifndef FILTER_H
#define FILTER_H
#define MAX_SIDE 2048
#define MAX_WINDOW 31
#define MAX_THREADS 1024

typedef struct {
    int rows, cols, window, passes;
    double kernel[MAX_WINDOW * MAX_WINDOW];
} Filter;

double *sequential(const Filter *f, double *a, double *b);
double *parallel(const Filter *f, double *a, double *b, int threads);
#endif
