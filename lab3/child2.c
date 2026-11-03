#include "ipc.h"

static void replace_spaces(char *data, size_t n)
{
    for (size_t i = 0; i < n; ++i) {
        switch (data[i]) {
        case ' ': case '\t': case '\v': case '\f': case '\r':
            data[i] = '_';
            break;
        }
    }
}

int main(void)
{
    return run_child(SECOND, replace_spaces);
}
