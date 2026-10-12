#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <stdint.h>
#include <time.h>
#include <unistd.h>
#include "filter.h"

static double input[MAX_SIDE*MAX_SIDE], work[MAX_SIDE*MAX_SIDE], scratch[MAX_SIDE*MAX_SIDE];
static Filter f;

static void emit(int fd, const char *s, size_t len)
{
    while (len) {
        ssize_t n = write(fd, s, len);
        if (n < 0 && errno == EINTR) continue;
        if (n <= 0) _exit(1);
        s += n;
        len -= (size_t)n;
    }
}
#define PRINT(s) emit(1, s, sizeof(s)-1)
#define FAIL(s) do { emit(2, s "\n", sizeof(s)); _exit(1); } while (0)

static int integer(const char *s, int max)
{
    int n = 0;
    for (; *s; ++s) {
        if (*s < '0' || *s > '9') FAIL("Expected positive integer");
        n = n*10 + (*s-'0');
        if (n > max) FAIL("Parameter too large");
    }
    if (!n) FAIL("Expected positive integer");
    return n;
}

static int next_char(void)
{
    static unsigned char buf[8192];
    static ssize_t pos, size;
    if (pos == size) {
        do size = read(0, buf, sizeof buf); while (size < 0 && errno == EINTR);
        if (size < 0) FAIL("read failed");
        if (!size) return -1;
        pos = 0;
    }
    return buf[pos++];
}

static int space(int c)
{
    return c == ' ' || (c >= 9 && c <= 13);
}

static double number(void)
{
    int c, digits = 0, point = 0;
    do c = next_char(); while (space(c));
    int sign = c == '-' ? -1 : 1;
    if (c == '-' || c == '+') c = next_char();
    double n = 0, scale = 1;
    while (c != -1 && !space(c)) {
        if (c == '.' && !point) point = 1;
        else if (c >= '0' && c <= '9' && digits < 16) {
            n = n*10 + (c-'0');
            if (point) scale *= 10;
            ++digits;
        } else FAIL("Invalid decimal input");
        c = next_char();
    }
    if (!digits) FAIL("Missing number");
    return sign*n/scale;
}

static void decimal(double n)
{
    if (!(n > -1e13 && n < 1e13)) FAIL("Output outside supported range");
    char buf[32], *p = buf + sizeof buf;
    uint64_t v = (uint64_t)((n < 0 ? -n : n)*1000000 + 0.5);
    int negative = n < 0 && v;
    for (int i = 0; i < 6; ++i) {
        *--p = '0' + v%10;
        v /= 10;
    }
    *--p = '.';
    do {
        *--p = '0' + v%10;
        v /= 10;
    } while (v);
    if (negative) *--p = '-';
    emit(1, p, (size_t)(buf + sizeof buf - p));
}

static int64_t now(void)
{
    struct timespec t;
    if (clock_gettime(CLOCK_MONOTONIC, &t)) FAIL("clock_gettime failed");
    return (int64_t)t.tv_sec*1000000000 + t.tv_nsec;
}

int main(int argc, char **argv)
{
    int bench = argc == 8 && argv[7][0] == '-' && argv[7][1] == 'b' && !argv[7][2];
    if ((!bench && argc != 7) || argv[1][0] != '-' || argv[1][1] != 't' || argv[1][2])
        FAIL("Usage: ./lab2 -t threads rows cols window K [-b]");
    int threads = integer(argv[2], MAX_THREADS);
    f.rows = integer(argv[3], MAX_SIDE);
    f.cols = integer(argv[4], MAX_SIDE);
    f.window = integer(argv[5], MAX_WINDOW);
    f.passes = integer(argv[6], 1000000);
    if (!(f.window % 2)) FAIL("Window must be odd");
    if (threads > f.rows) threads = f.rows;
    int count = f.rows*f.cols;
    for (int i = 0; i < count; ++i) input[i] = number();
    for (int i = 0; i < f.window*f.window; ++i) f.kernel[i] = number();

    for (int i = 0; i < count; ++i) {
        work[i] = input[i];
        scratch[i] = 0;
    }
    int64_t start = now();
    double *ref = sequential(&f, work, scratch);
    int64_t seq = now()-start;
    // Сохраняем эталон, освобождая второй буфер для параллельной версии.
    double *free_buf = ref == work ? scratch : work;
    start = now();
    double *result = parallel(&f, input, free_buf, threads);
    int64_t par = now()-start;
    if (!result) FAIL("pthread_create or pthread_join failed");
    for (int i = 0; i < count; ++i)
        if (result[i] != ref[i]) FAIL("Results differ");
    PRINT("sequential_ms "); decimal(seq/1e6);
    PRINT("\nparallel_ms "); decimal(par/1e6);
    PRINT("\n");
    if (bench) return 0;
    for (int i = 0; i < count; ++i) {
        decimal(result[i]);
        if ((i+1)%f.cols) PRINT(" ");
        else PRINT("\n");
    }
    return 0;
}
