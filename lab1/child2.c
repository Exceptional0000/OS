#include "io.h"

int main(void)
{
    char buf[4096];
    ssize_t n;
    while ((n = read_retry(STDIN_FILENO, buf, sizeof buf)) > 0) {
        for (ssize_t i = 0; i < n; ++i) {
            // LF разделяет строки и сохраняется в выводе.
            switch (buf[i]) {
            case ' ': case '\t': case '\v': case '\f': case '\r':
                buf[i] = '_';
                break;
            }
        }
        if (write_all(STDOUT_FILENO, buf, (size_t)n) < 0) {
            ERROR("child2: write failed");
            return 1;
        }
    }
    if (n < 0) {
        ERROR("child2: read failed");
        return 1;
    }
    return 0;
}
