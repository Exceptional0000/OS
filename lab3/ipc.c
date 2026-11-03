#include "ipc.h"
#include "io.h"
#include <fcntl.h>
#include <sys/mman.h>

static void make_name(char *name, int index, pid_t pid)
{
    *name++ = '/';
    *name++ = 'l';
    *name++ = '3';
    *name++ = 'a' + index;
    char digits[16];
    int n = 0;
    do {
        digits[n++] = '0' + pid % 10;
        pid /= 10;
    } while (pid);
    while (n) *name++ = digits[--n];
    *name = 0;
}

int connect_ipc(Ipc *ipc, int owner)
{
    pid_t pid = owner ? getpid() : getppid();
    for (int i = 0; i <= COUNT; ++i)
        make_name(ipc->names[i], i, pid);

    int flags = owner ? O_CREAT | O_EXCL : 0;
    int fd = shm_open(ipc->names[COUNT], O_RDWR | flags, 0600);
    if (fd < 0) {
        ERROR("shm_open failed");
        return -1;
    }
    ipc->owned[COUNT] = owner;
    if (owner && ftruncate(fd, sizeof(Block)) < 0) {
        ERROR("ftruncate failed");
        close(fd);
        return -1;
    }
    Block *block = mmap(NULL, sizeof(Block), PROT_READ | PROT_WRITE,
                        MAP_SHARED, fd, 0);
    close(fd);
    if (block == MAP_FAILED) {
        ERROR("mmap failed");
        return -1;
    }
    ipc->block = block;

    for (int i = 0; i < COUNT; ++i) {
        sem_t *s = sem_open(ipc->names[i], flags, 0600, 0);
        if (s == SEM_FAILED) {
            ERROR("sem_open failed");
            return -1;
        }
        ipc->sem[i] = s;
        ipc->owned[i] = owner;
    }
    return 0;
}

int remove_names(Ipc *ipc)
{
    int failed = 0;
    for (int i = 0; i <= COUNT; ++i) {
        if (!ipc->owned[i]) continue;
        int rc = i == COUNT ? shm_unlink(ipc->names[i]) : sem_unlink(ipc->names[i]);
        if (rc < 0) failed = 1;
        else ipc->owned[i] = 0;
    }
    if (failed) ERROR("IPC unlink failed");
    return failed;
}

int disconnect_ipc(Ipc *ipc)
{
    int failed = remove_names(ipc);
    for (int i = 0; i < COUNT; ++i)
        if (ipc->sem[i] && sem_close(ipc->sem[i]) < 0) failed = 1;
    if (ipc->block && munmap(ipc->block, sizeof(Block)) < 0) failed = 1;
    if (failed) ERROR("IPC cleanup failed");
    return failed;
}

int wait_sem(sem_t *sem)
{
    int rc;
    do rc = sem_wait(sem); while (rc < 0 && errno == EINTR);
    return rc;
}

int run_child(int stage, void (*transform)(char *, size_t))
{
    Ipc ipc = {0};
    int failed = 1;
    if (connect_ipc(&ipc, 0) < 0) goto end;
    // Подтверждаем, что все именованные объекты уже открыты.
    if (sem_post(ipc.sem[DONE]) < 0) goto end;
    for (;;) {
        if (wait_sem(ipc.sem[stage]) < 0) break;
        size_t n = ipc.block->size;
        if (n > sizeof ipc.block->data) break;
        if (!n) {
            failed = 0;
            break;
        }
        transform(ipc.block->data, n);
        if (sem_post(ipc.sem[stage + 1]) < 0) break;
    }
end:
    if (failed) ERROR("child: IPC failure");
    return failed | disconnect_ipc(&ipc);
}
