#include <dlfcn.h>
#include "cli.h"

#ifdef __APPLE__
#define EXT ".dylib"
#else
#define EXT ".so"
#endif

static void *handle;
static int current;

static int load(Functions *api)
{
    const char *path = current == 1 ? "./lib2" EXT : "./lib1" EXT;
    void *next = dlopen(path, RTLD_NOW | RTLD_LOCAL);
    if (!next) {
        error_text(dlerror());
        return -1;
    }
    Functions candidate;
    candidate.derivative = (Function)dlsym(next, "cos_derivative");
    candidate.area = (Function)dlsym(next, "area");
    if (!candidate.derivative || !candidate.area) {
        error_text("Missing cos_derivative or area");
        dlclose(next);
        return -1;
    }
    // До проверки обоих символов старая библиотека остаётся доступной.
    if (handle && dlclose(handle)) {
        error_text(dlerror());
        dlclose(next);
        return -1;
    }
    handle = next;
    *api = candidate;
    current = current == 1 ? 2 : 1;
    return current;
}

int main(void)
{
    Functions api;
    if (load(&api) < 0) return 1;
    int status = run(&api, load);
    if (dlclose(handle)) {
        error_text(dlerror());
        return 1;
    }
    return status;
}
