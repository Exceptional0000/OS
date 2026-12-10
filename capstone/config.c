#include "dag.h"
#include <fcntl.h>

Job jobs[MAX];
int count;
static char text[65537];

static int equal(const char *a, const char *b)
{
    while (*a && *a == *b) { ++a; ++b; }
    return *a == *b;
}

static char *trim(char *s)
{
    while (*s == ' ') ++s;
    char *end = s;
    while (*end) ++end;
    while (end > s && (end[-1] == ' ' || end[-1] == '\r')) --end;
    *end = 0;
    return s;
}

static int name_ok(const char *s)
{
    if (!*s) return 0;
    for (; *s; ++s)
        if (!(*s >= 'a' && *s <= 'z') && !(*s >= 'A' && *s <= 'Z') &&
            !(*s >= '0' && *s <= '9') && *s != '_' && *s != '-') return 0;
    return 1;
}

static int find(const char *name)
{
    for (int i = 0; i < count; ++i)
        if (equal(jobs[i].name, name)) return i;
    return -1;
}

// Поддерживаем только поля формата из examples/demo.yaml.
static int parse_line(char *line)
{
    int indent = 0;
    while (line[indent] == ' ') ++indent;
    char *key = trim(line);
    if (!*key || *key == '#') return 1;
    char *value = key;
    while (*value && *value != ':') ++value;
    if (!*value) return 0;
    *value++ = 0;
    if (*value && *value != ' ') return 0;
    value = trim(value);
    if (!indent) {
        if (*value || !name_ok(key) || count == MAX || find(key) >= 0) return 0;
        jobs[count++].name = key;
        return 1;
    }
    if (indent != 2 || !count || !*value) return 0;
    Job *j = &jobs[count-1];
    if (equal(key, "barrier") && !j->barrier && name_ok(value)) {
        j->barrier = value;
        return 1;
    }
    char *last = value;
    while (last[1]) ++last;
    if (last == value) return 0;
    if (equal(key, "cmd") && !j->command && *value == '\'' && *last == '\'') {
        *last = 0;
        j->command = value + 1;
        for (char *p = j->command; *p; ++p)
            if (*p == '\'') return 0;
        return *trim(j->command) != 0;
    }
    if (equal(key, "needs") && !j->needs && *value == '[' && *last == ']') {
        *last = 0;
        j->needs = trim(value + 1);
        return 1;
    }
    return 0;
}

static int dependencies(void)
{
    for (int i = 0; i < count; ++i) {
        if (!jobs[i].command) return 0;
        char *s = jobs[i].needs;
        if (!s || !*s) continue;
        for (;;) {
            char *end = s;
            while (*end && *end != ',') ++end;
            int more = *end == ',';
            *end = 0;
            int k = find(trim(s));
            if (k < 0 || jobs[i].depends[k]) return 0;
            jobs[i].depends[k] = 1;
            if (!more) break;
            s = end + 1;
        }
    }
    return 1;
}

static int connected(void)
{
    int seen[MAX] = {1};
    for (int pass = 0; pass < count; ++pass)
        for (int i = 0; i < count; ++i)
            if (seen[i])
                for (int j = 0; j < count; ++j)
                    if (jobs[i].depends[j] || jobs[j].depends[i]) seen[j] = 1;
    for (int i = 0; i < count; ++i)
        if (!seen[i]) return 0;
    return 1;
}

int ready(int i)
{
    if (jobs[i].pid || jobs[i].done) return 0;
    for (int j = 0; j < count; ++j)
        if (jobs[i].depends[j] && !jobs[j].done) return 0;
    return 1;
}

// Пробный запуск без создания процессов. В непустом DAG всегда
// есть старт и финиш. Если застряли раньше конца, в графе цикл.
static int acyclic(void)
{
    for (int step = 0; step < count; ++step) {
        int i = 0;
        while (i < count && !ready(i)) ++i;
        if (i == count) return 0;
        jobs[i].done = 1;
    }
    for (int i = 0; i < count; ++i) jobs[i].done = 0;
    return 1;
}

int load_graph(const char *file)
{
    int fd = open(file, O_RDONLY);
    if (fd < 0) { ERROR("Cannot open YAML"); return 0; }
    size_t n = 0;
    ssize_t r;
    while ((r = read_retry(fd, text+n, sizeof text-n)) > 0) n += r;
    close(fd);
    if (r < 0 || n == sizeof text) { ERROR("Cannot read YAML or file too large"); return 0; }
    char *line = text;
    for (size_t i = 0; i <= n; ++i) {
        if (i < n && !text[i]) { ERROR("Invalid YAML"); return 0; }
        if (i == n || text[i] == '\n') {
            text[i] = 0;
            if (!parse_line(line)) { ERROR("Invalid YAML field"); return 0; }
            line = text+i+1;
        }
    }
    if (!count || !dependencies()) { ERROR("Missing job or invalid dependency"); return 0; }
    if (!connected()) { ERROR("Disconnected graph"); return 0; }
    if (!acyclic()) { ERROR("Cycle in graph"); return 0; }

    // Если ждём A, ждём и всех участников её барьера.
    for (int i = 0; i < count; ++i)
        for (int j = 0; j < count; ++j)
            if (jobs[i].depends[j] && jobs[j].barrier)
                for (int k = 0; k < count; ++k)
                    if (jobs[k].barrier && equal(jobs[j].barrier, jobs[k].barrier))
                        jobs[i].depends[k] = 1;

    if (!acyclic()) { ERROR("Cycle caused by barrier"); return 0; }
    return 1;
}
