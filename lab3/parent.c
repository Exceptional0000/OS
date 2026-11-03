#include "ipc.h"
#include "io.h"
#include <signal.h>
#include <sys/wait.h>

static volatile sig_atomic_t stopped;
static sem_t *done;

// Если exec не удался, родитель не должен навсегда остаться в sem_wait.
static void child_exit(int sig)
{
    (void)sig;
    int saved = errno;
    stopped = 1;
    sem_post(done);
    errno = saved;
}

static int exchange(Ipc *ipc)
{
    for (int i = 0; i < 2; ++i)
        if (wait_sem(done) < 0 || stopped) return 1;
    if (remove_names(ipc)) return 1;

    Block *b = ipc->block;
    for (;;) {
        if (stopped) return 1;
        ssize_t n = read(STDIN_FILENO, b->data, sizeof b->data);
        if (n < 0 && errno == EINTR) continue;
        if (n < 0) {
            ERROR("parent: read failed");
            return 1;
        }
        b->size = (size_t)n;
        if (sem_post(ipc->sem[FIRST]) < 0) return 1;
        // Нулевой размер завершает оба процесса без обработки данных.
        if (!n) return sem_post(ipc->sem[SECOND]) < 0;
        if (wait_sem(done) < 0 || stopped) return 1;
        if (write_all(STDOUT_FILENO, b->data, (size_t)n) < 0) {
            ERROR("parent: write failed");
            return 1;
        }
    }
}

int main(void)
{
    Ipc ipc = {0};
    if (connect_ipc(&ipc, 1) < 0) {
        disconnect_ipc(&ipc);
        return 1;
    }
    done = ipc.sem[DONE];
    struct sigaction action = {0};
    action.sa_handler = child_exit;
    action.sa_flags = SA_NOCLDSTOP;
    sigemptyset(&action.sa_mask);
    if (signal(SIGPIPE, SIG_IGN) == SIG_ERR || sigaction(SIGCHLD, &action, NULL) < 0) {
        ERROR("parent: signal setup failed");
        disconnect_ipc(&ipc);
        return 1;
    }
    const char *paths[] = {"./child1", "./child2"};
    pid_t children[2];
    int count = 0;
    for (; count < 2; ++count) {
        pid_t pid = fork();
        if (pid < 0) {
            ERROR("parent: fork failed");
            break;
        }
        if (!pid) {
            execl(paths[count], paths[count], (char *)0);
            ERROR("child: exec failed");
            _exit(127);
        }
        children[count] = pid;
    }
    int failed = count != 2 || exchange(&ipc);
    if (failed) {
        ERROR("parent: exchange failed");
        for (int i = 0; i < count; ++i) kill(children[i], SIGTERM);
    }
    for (int i = 0; i < count; ++i) {
        int status;
        pid_t rc;
        do rc = waitpid(children[i], &status, 0); while (rc < 0 && errno == EINTR);
        if (rc < 0 || !WIFEXITED(status) || WEXITSTATUS(status)) {
            ERROR("parent: child failed");
            failed = 1;
        }
    }
    signal(SIGCHLD, SIG_DFL);
    return failed | disconnect_ipc(&ipc);
}
