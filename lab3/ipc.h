#ifndef IPC_H
#define IPC_H
#include <semaphore.h>
#include <stddef.h>

enum { FIRST, SECOND, DONE, COUNT };
typedef struct {
    size_t size;
    char data[4096];
} Block;

typedef struct {
    Block *block;
    sem_t *sem[COUNT];
    char names[COUNT + 1][32];
    int owned[COUNT + 1];
} Ipc;

int connect_ipc(Ipc *ipc, int owner);
int remove_names(Ipc *ipc);
int disconnect_ipc(Ipc *ipc);
int wait_sem(sem_t *sem);
int run_child(int stage, void (*transform)(char *, size_t));
#endif
