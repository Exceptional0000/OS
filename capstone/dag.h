#ifndef DAG_H
#define DAG_H
#include "io.h"
#define MAX 64

typedef struct {
    char *name, *command, *barrier, *needs;
    int depends[MAX];
    pid_t pid;
    int done;
} Job;

extern Job jobs[MAX];
extern int count;
int ready(int i);
int load_graph(const char *file);
#endif
