#define _GNU_SOURCE

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <fcntl.h>
#include <time.h>
#include <sys/file.h>
#include <sys/shm.h>
#include "message.h"

#define DATA_LOCK_PATH "./ipc.lock"

void get_time(char *buffer, size_t size) {
    time_t now = time(NULL);
    struct tm *timeinfo = localtime(&now);
    strftime(buffer, size, "%H:%M:%S", timeinfo);
}

int main(void) {
    int data_fd = open(DATA_LOCK_PATH, O_CREAT | O_RDWR, 0666);
    if (data_fd == -1) {
        perror("open " DATA_LOCK_PATH);
        return 1;
    }

    printf("reader started, pid=%d\n", (int)getpid());

    int shm_id = -1;
    msg_t *msg = NULL;

    printf("waiting for sender...\n");
    for (;;) {
        shm_id = shmget(SHM_KEY, sizeof(msg_t), 0);
        if (shm_id == -1) {
            struct timespec delay = {0, 200000000};
            nanosleep(&delay, NULL);
            continue;
        }

        msg = shmat(shm_id, NULL, 0);
        if (msg == (void *)-1) {
            perror("shmat");
            close(data_fd);
            return 1;
        }
        break;
    }

    for (;;) {
        if (flock(data_fd, LOCK_EX) == -1) {
            if (errno == EINTR) {
                continue;
            }
            perror("flock data");
            break;
        }

        if (msg->kind == MSG_KIND_STRING) {
            char timebuf[64];
            get_time(timebuf, sizeof(timebuf));
            printf("%s reader pid=%d received: %s\n", timebuf, (int)getpid(), msg->text);
            fflush(stdout);
            msg->kind = MSG_KIND_EMPTY;
        } else if (msg->kind == MSG_KIND_FINISH) {
            if (flock(data_fd, LOCK_UN) == -1) {
                perror("flock data unlock");
            }
            printf("sender finished, reader pid=%d\n", (int)getpid());
            break;
        }

        if (flock(data_fd, LOCK_UN) == -1) {
            perror("flock data unlock");
            break;
        }

        sleep(1);
    }

    if (shmdt(msg) == -1) {
        perror("shmdt");
    }
    close(data_fd);

    printf("reader stopped, pid=%d\n", (int)getpid());
    return 0;
}
