#ifndef IO_H
#define IO_H

#include <errno.h>
#include <unistd.h>

static inline ssize_t read_retry(int fd, void *buf, size_t size)
{
    ssize_t n;
    do {
        n = read(fd, buf, size);
    } while (n < 0 && errno == EINTR);
    return n;
}

static inline int write_all(int fd, const char *buf, size_t size)
{
    while (size > 0) {
        ssize_t n = write(fd, buf, size);
        if (n < 0 && errno == EINTR)
            continue;
        if (n <= 0)
            return -1;
        buf += n;
        size -= (size_t)n;
    }
    return 0;
}

#define ERROR(msg) ((void)write_all(STDERR_FILENO, msg "\n", sizeof(msg)))

#endif
