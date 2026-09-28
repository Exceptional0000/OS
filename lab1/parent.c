#define _POSIX_C_SOURCE 200809L
#include <signal.h>
#include <sys/wait.h>
#include "io.h"

enum { TO_FIRST, BETWEEN, FROM_SECOND, COUNT };
enum { READ_END, WRITE_END };

static void close_pipes(int pipes[][2], int count)
{
    for (int i = 0; i < count; ++i) {
        close(pipes[i][READ_END]);
        close(pipes[i][WRITE_END]);
    }
}

static pid_t start_child(int pipes[][2], int stage, const char *path)
{
    pid_t pid = fork();
    if (pid != 0)
        return pid;

    if (dup2(pipes[stage][READ_END], STDIN_FILENO) < 0 ||
        dup2(pipes[stage + 1][WRITE_END], STDOUT_FILENO) < 0) {
        ERROR("child: dup2 failed");
        _exit(1);
    }
    close_pipes(pipes, COUNT);
    execl(path, path, (char *)0);
    ERROR("child: exec failed");
    _exit(127);
}

static int wait_child(pid_t pid)
{
    int status;
    while (waitpid(pid, &status, 0) < 0) {
        if (errno == EINTR)
            continue;
        ERROR("parent: waitpid failed");
        return 1;
    }
    if (!WIFEXITED(status) || WEXITSTATUS(status) != 0) {
        ERROR("parent: child failed");
        return 1;
    }
    return 0;
}

static int exchange(int out, int in)
{
    // Оба преобразования сохраняют размер блока. Читаем ответ до
    // отправки следующего блока, чтобы каналы не заполнились по кругу.
    char buf[4096];
    ssize_t n;
    while ((n = read_retry(STDIN_FILENO, buf, sizeof buf)) > 0) {
        if (write_all(out, buf, (size_t)n) < 0) {
            ERROR("parent: pipe write failed");
            return 1;
        }
        while (n > 0) {
            ssize_t got = read_retry(in, buf, (size_t)n);
            if (got <= 0) {
                ERROR("parent: incomplete response");
                return 1;
            }
            if (write_all(STDOUT_FILENO, buf, (size_t)got) < 0) {
                ERROR("parent: stdout write failed");
                return 1;
            }
            n -= got;
        }
    }
    if (n < 0) {
        ERROR("parent: stdin read failed");
        return 1;
    }
    return 0;
}

int main(void)
{
    int pipes[COUNT][2];
    if (signal(SIGPIPE, SIG_IGN) == SIG_ERR) {
        ERROR("parent: signal failed");
        return 1;
    }
    for (int i = 0; i < COUNT; ++i) {
        if (pipe(pipes[i]) < 0) {
            ERROR("parent: pipe failed");
            close_pipes(pipes, i);
            return 1;
        }
    }
    pid_t first = start_child(pipes, TO_FIRST, "./child1");
    if (first < 0) {
        ERROR("parent: fork failed");
        close_pipes(pipes, COUNT);
        return 1;
    }
    pid_t second = start_child(pipes, BETWEEN, "./child2");
    if (second < 0) {
        ERROR("parent: fork failed");
        close_pipes(pipes, COUNT);
        wait_child(first);
        return 1;
    }

    close(pipes[TO_FIRST][READ_END]);
    close(pipes[BETWEEN][READ_END]);
    close(pipes[BETWEEN][WRITE_END]);
    close(pipes[FROM_SECOND][WRITE_END]);

    int out = pipes[TO_FIRST][WRITE_END];
    int in = pipes[FROM_SECOND][READ_END];
    int failed = exchange(out, in);
    close(out);
    close(in);
    failed |= wait_child(first);
    failed |= wait_child(second);
    return failed;
}
