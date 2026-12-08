#define _GNU_SOURCE

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <time.h>
#include <sys/file.h>
#include <sys/shm.h>
#include "message.h"

#define LOCK_PATH "./sender.lock"
#define DATA_LOCK_PATH "./ipc.lock"

static volatile sig_atomic_t running = 1;

void on_signal(int signum) {
    (void)signum;
    running = 0;
}

void get_time(char *buffer, size_t size) {
    time_t now = time(NULL);
    struct tm *timeinfo = localtime(&now);
    strftime(buffer, size, "%H:%M:%S", timeinfo);
}

int main(void) {
    if (signal(SIGINT, on_signal) == SIG_ERR) {
        perror("signal(SIGINT)");
        return 1;
    }
    if (signal(SIGTERM, on_signal) == SIG_ERR) {
        perror("signal(SIGTERM)");
        return 1;
    }

    int lock_fd = open(LOCK_PATH, O_CREAT | O_RDWR, 0666);
    if (lock_fd == -1) {
        perror("open " LOCK_PATH);
        return 1;
    }

    if (flock(lock_fd, LOCK_EX | LOCK_NB) == -1) {
        if (errno == EWOULDBLOCK) {
            printf("sender is already running\n");
        } else {
            perror("flock");
        }
        close(lock_fd);
        return 1;
    }

    int data_fd = open(DATA_LOCK_PATH, O_CREAT | O_RDWR, 0666);
    if (data_fd == -1) {
        perror("open " DATA_LOCK_PATH);
        close(lock_fd);
        return 1;
    }

    int shm_id = shmget(SHM_KEY, sizeof(msg_t), PERMS | IPC_CREAT | IPC_EXCL);
    if (shm_id == -1) {
        perror("shmget");
        close(data_fd);
        close(lock_fd);
        return 1;
    }

    msg_t *msg = shmat(shm_id, NULL, 0);
    if (msg == (void *)-1) {
        perror("shmat");
        shmctl(shm_id, IPC_RMID, NULL);
        close(data_fd);
        close(lock_fd);
        return 1;
    }

    msg->kind = MSG_KIND_EMPTY;
    msg->text[0] = '\0';

    while (running) {
        if (flock(data_fd, LOCK_EX) == -1) {
            if (errno == EINTR) {
                continue;
            }
            perror("flock data");
            break;
        }

        if (running && msg->kind == MSG_KIND_EMPTY) {
            char timebuf[64];
            get_time(timebuf, sizeof(timebuf));
            snprintf(msg->text, MAX_TEXT, "message at %s, pid=%d", timebuf, (int)getpid());
            msg->kind = MSG_KIND_STRING;
            printf("sent: %s\n", msg->text);
            fflush(stdout);
        }

        if (flock(data_fd, LOCK_UN) == -1) {
            perror("flock data unlock");
            break;
        }

        sleep(1);
    }

    if (flock(data_fd, LOCK_EX) == -1) {
        perror("flock finish");
    } else {
        msg->kind = MSG_KIND_FINISH;
        if (flock(data_fd, LOCK_UN) == -1) {
            perror("flock finish unlock");
        }
    }

    if (shmdt(msg) == -1) {
        perror("shmdt");
    }
    if (shmctl(shm_id, IPC_RMID, NULL) == -1) {
        perror("shmctl");
    }
    close(data_fd);
    flock(lock_fd, LOCK_UN);
    close(lock_fd);
    unlink(DATA_LOCK_PATH);
    unlink(LOCK_PATH);

    printf("sender stopped, pid=%d\n", (int)getpid());
    return 0;
}
