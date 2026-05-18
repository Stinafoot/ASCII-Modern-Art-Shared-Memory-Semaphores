#ifndef BINARY_SEM_H
#define BINARY_SEM_H

#include <stdio.h>
#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/sem.h>
#include <errno.h>

#include "semun.h"

void set_sem_value(int semid, int semnum, int value) {
    union semun sem_union;
    sem_union.val = value;

    if (semctl(semid, semnum, SETVAL, sem_union) == -1) {
        perror("semctl SETVAL");
    }
}

void reserveSem(int semid, int semnum) {
    struct sembuf sb;

    sb.sem_num = semnum;
    sb.sem_op = -1;
    sb.sem_flg = 0;

    if (semop(semid, &sb, 1) == -1) {
        perror("semop reserve");
    }
}

void releaseSem(int semid, int semnum) {
    struct sembuf sb;

    sb.sem_num = semnum;
    sb.sem_op = 1;
    sb.sem_flg = 0;

    if (semop(semid, &sb, 1) == -1) {
        perror("semop release");
    }
}

#endif
