#include "dag.h"
#include <signal.h>
#include <sys/wait.h>

static void log_job(const char *event, int i)
{
    const char *name = jobs[i].name;
    size_t n = 0;
    while (name[n]) ++n;
    size_t length = 0;
    while (event[length]) ++length;
    write_all(2, event, length);
    write_all(2, name, n);
    write_all(2, "\n", 1);
}

static int start(int i)
{
    pid_t pid = fork();
    if (pid < 0) return 0;
    if (!pid) {
        if (setpgid(0, 0) < 0) _exit(126);
        execl("/bin/sh", "sh", "-c", jobs[i].command, (char *)0);
        _exit(127);
    }
    jobs[i].pid = pid;
    // Создаём группу также со стороны родителя на случай ранней отмены.
    if (setpgid(pid, pid) < 0 && errno != EACCES && errno != ESRCH) return 0;
    log_job("RUN ", i);
    return 1;
}

static int cancel(void)
{
    for (int i = 0; i < count; ++i) {
        pid_t pid = jobs[i].pid;
        if (pid > 0) {
            log_job("STOP ", i);
            kill(-pid, SIGKILL);
            kill(pid, SIGKILL);
        }
    }
    while (wait(NULL) > 0 || errno == EINTR) {}
    return 1;
}

int main(int argc, char **argv)
{
    if (argc != 3) {
        ERROR("Usage: ./dag file.yaml max_jobs");
        return 1;
    }
    int limit = 0;
    for (char *s = argv[2]; *s; ++s) {
        if (*s < '0' || *s > '9' || limit > MAX) { limit = 0; break; }
        limit = limit*10 + (*s-'0');
    }
    if (!limit || limit > MAX) { ERROR("Expected limit 1..64"); return 1; }
    if (!load_graph(argv[1])) return 1;

    int running = 0, finished = 0;
    while (finished < count) {
        for (int i = 0; i < count && running < limit; ++i) {
            if (!ready(i)) continue;
            if (!start(i)) { ERROR("Cannot start job"); return cancel(); }
            ++running;
        }
        int status;
        pid_t pid;
        do pid = wait(&status); while (pid < 0 && errno == EINTR);
        if (pid < 0) { ERROR("wait failed"); return cancel(); }
        int i = 0;
        while (jobs[i].pid != pid) ++i;
        jobs[i].pid = 0;
        if (!WIFEXITED(status) || WEXITSTATUS(status) != 0) {
            log_job("FAIL ", i);
            kill(-pid, SIGKILL);
            return cancel();
        }
        jobs[i].done = 1;
        log_job("DONE ", i);
        --running;
        ++finished;
    }
    return 0;
}
