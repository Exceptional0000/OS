#include "ipc.h"

static void lowercase(char *data, size_t n)
{
    for (size_t i = 0; i < n; ++i)
        if (data[i] >= 'A' && data[i] <= 'Z')
            data[i] += 'a' - 'A';
}

int main(void)
{
    return run_child(FIRST, lowercase);
}
