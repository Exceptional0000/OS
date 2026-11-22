#include "cli.h"
#include <errno.h>
#include <stdint.h>
#include <unistd.h>

static int output(int fd, const char *s, size_t size)
{
    while (size) {
        ssize_t n = write(fd, s, size);
        if (n < 0 && errno == EINTR) continue;
        if (n <= 0) return -1;
        s += n;
        size -= (size_t)n;
    }
    return 0;
}

void error_text(const char *s)
{
    size_t n = 0;
    while (s[n]) ++n;
    output(2, s, n);
    output(2, "\n", 1);
}

static int print_result(double x)
{
    char buf[32], *p = buf + sizeof buf;
    uint64_t value = (uint64_t)((x < 0 ? -x : x) * 1000000 + 0.5);
    int negative = x < 0 && value;
    *--p = '\n';
    for (int i = 0; i < 6; ++i) {
        *--p = '0' + value % 10;
        value /= 10;
    }
    *--p = '.';
    do {
        *--p = '0' + value % 10;
        value /= 10;
    } while (value);
    if (negative) *--p = '-';
    return output(1, p, (size_t)(buf + sizeof buf - p));
}

static int space(char c)
{
    return c == ' ' || c == '\t' || c == '\r';
}

static const char *skip(const char *s)
{
    while (space(*s)) ++s;
    return s;
}

static const char *number(const char *s, float *result)
{
    s = skip(s);
    int sign = *s == '-' ? -1 : 1;
    if (*s == '-' || *s == '+') ++s;
    double n = 0, scale = 1;
    int dot = 0, digits = 0;
    while (*s && !space(*s)) {
        if (*s == '.' && !dot) dot = 1;
        else if (*s >= '0' && *s <= '9') {
            n = n * 10 + (*s - '0');
            if (dot) scale *= 10;
            ++digits;
        } else return NULL;
        ++s;
    }
    if (!digits || n / scale > 1000000) return NULL;
    *result = (float)(sign * n / scale);
    return s;
}

static int command(const char *line, Functions *api, int (*toggle)(Functions *))
{
    const char *s = skip(line);
    if (!*s) return 0;
    char op = *s++;
    if (op == '0' && !*skip(s) && toggle) {
        int id = toggle(api);
        if (id < 0) return 1;
        return output(1, id == 1 ? "lib1\n" : "lib2\n", 5);
    }
    float a, b;
    if ((op != '1' && op != '2') || !space(*s) ||
        !(s = number(s, &a)) || !(s = number(s, &b)) || *skip(s)) {
        error_text("Expected: 1 a dx | 2 a b | 0 (program2 only)");
        return 1;
    }
    if (op == '1' && b > -0.000001f && b < 0.000001f) {
        error_text("Expected |dx| >= 0.000001");
        return 1;
    }
    if (op == '2' && (a <= 0 || b <= 0)) {
        error_text("Sides must be positive");
        return 1;
    }
    return print_result(op == '1' ? api->derivative(a,b) : api->area(a,b));
}

int run(Functions *api, int (*toggle)(Functions *))
{
    char line[256];
    size_t len = 0;
    int failed = 0;
    for (;;) {
        char c;
        ssize_t n = read(0, &c, 1);
        if (n < 0 && errno == EINTR) continue;
        if (n < 0) {
            error_text("read failed");
            return 1;
        }
        if (n && c != '\n') {
            if (!c) len = sizeof line;
            else if (len < sizeof line) line[len++] = c;
            continue;
        }
        if (len == sizeof line) {
            error_text("Invalid or oversized command");
            failed = 1;
        } else {
            line[len] = 0;
            int rc = command(line, api, toggle);
            if (rc < 0) return 1;
            failed |= rc;
        }
        if (!n) return failed;
        len = 0;
    }
}
