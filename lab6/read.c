#define _GNU_SOURCE

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <time.h>
#include <sys/sem.h>
#include <sys/shm.h>
#include "message.h"

void get_time(char *buffer, size_t size) {
    time_t now = time(NULL);
    struct tm *timeinfo = localtime(&now);
    strftime(buffer, size, "%H:%M:%S", timeinfo);
}

int main(void) {
    int sem_id = semget(SEM_KEY, 1, 0);
    if (sem_id == -1) {
        perror("semget");
        return 1;
    }

    int shm_id = shmget(SHM_KEY, sizeof(msg_t), 0);
    if (shm_id == -1) {
        perror("shmget");
        return 1;
    }

    msg_t *msg = shmat(shm_id, NULL, 0);
    if (msg == (void *)-1) {
        perror("shmat");
        return 1;
    }

    struct sembuf lock_op = {0, -1, SEM_UNDO};
    struct sembuf unlock_op = {0, 1, SEM_UNDO};

    printf("reader started, pid=%d\n", (int)getpid());

    for (;;) {
        if (semop(sem_id, &lock_op, 1) == -1) {
            if (errno == EINTR) {
                continue;
            }
            perror("semop lock");
            break;
        }

        if (msg->kind == MSG_KIND_STRING) {
            char timebuf[64];
            get_time(timebuf, sizeof(timebuf));
            printf("%s reader pid=%d received: %s\n", timebuf, (int)getpid(), msg->text);
            fflush(stdout);
            msg->kind = MSG_KIND_EMPTY;
        } else if (msg->kind == MSG_KIND_FINISH) {
            if (semop(sem_id, &unlock_op, 1) == -1) {
                perror("semop unlock");
            }
            printf("sender finished, reader pid=%d\n", (int)getpid());
            break;
        }

        if (semop(sem_id, &unlock_op, 1) == -1) {
            perror("semop unlock");
            break;
        }

        sleep(1);
    }

    if (shmdt(msg) == -1) {
        perror("shmdt");
    }

    printf("reader stopped, pid=%d\n", (int)getpid());
    return 0;
}
