#include <pthread.h>
#include "filter.h"

typedef struct {
    const Filter *f;
    const double *src;
    double *dst;
    int begin, end;
} Task;

static void *process_rows(void *arg)
{
    const Task *task = arg;
    const Filter *f = task->f;
    int w = f->window, radius = w / 2;
    for (int y = task->begin; y < task->end; ++y) {
        for (int x = 0; x < f->cols; ++x) {
            double sum = 0;
            for (int i = 0; i < w; ++i) {
                int row = y + radius - i;
                if (row < 0 || row >= f->rows)
                    continue;
                for (int j = 0; j < w; ++j) {
                    int col = x + radius - j;
                    if (col >= 0 && col < f->cols)
                        sum += f->kernel[i*w+j] * task->src[row*f->cols+col];
                }
            }
            task->dst[y*f->cols+x] = sum;
        }
    }
    return NULL;
}

double *sequential(const Filter *f, double *a, double *b)
{
    for (int k = 0; k < f->passes; ++k) {
        Task task = {f, a, b, 0, f->rows};
        process_rows(&task);
        double *old = a;
        a = b;
        b = old;
    }
    return a;
}

double *parallel(const Filter *f, double *a, double *b, int threads)
{
    Task tasks[MAX_THREADS];
    pthread_t ids[MAX_THREADS];
    for (int k = 0; k < f->passes; ++k) {
        int i;
        for (i = 0; i < threads; ++i) {
            tasks[i] = (Task){f, a, b, i*f->rows/threads, (i+1)*f->rows/threads};
            if (i > 0 && pthread_create(&ids[i], NULL, process_rows, &tasks[i]))
                break;
        }
        if (i == threads)
            process_rows(&tasks[0]);

        // Следующий проход читает результат всех потоков предыдущего.
        for (int j = 1; j < i; ++j)
            if (pthread_join(ids[j], NULL))
                return NULL;
        if (i != threads)
            return NULL;
        double *old = a;
        a = b;
        b = old;
    }
    return a;
}
