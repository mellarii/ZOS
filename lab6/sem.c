#define _GNU_SOURCE

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <unistd.h>
#include <semaphore.h>
#include <sys/syscall.h>

#define ARRAY_SIZE 128

char shared_array[ARRAY_SIZE] = "Initial State";
unsigned long record_counter = 0;
sem_t sem;

void* writer_thread(void* arg) {
  (void)arg;
  while (1) {
    sem_wait(&sem);
    record_counter++;
    snprintf(shared_array, ARRAY_SIZE, "Record %lu", record_counter);
    sem_post(&sem);
    struct timespec ts = {1, 0};
    nanosleep(&ts, NULL);
  }
  return NULL;
}

void* reader_thread(void* arg) {
  (void)arg;
  while (1) {
    char local_buf[ARRAY_SIZE];
    sem_wait(&sem);
    snprintf(local_buf, sizeof(local_buf), "%s", shared_array);
    sem_post(&sem);

    long tid = syscall(SYS_gettid);
    printf("Reader TID: %ld | Array state: \"%s\"\n", tid, local_buf);
    fflush(stdout);

    struct timespec ts = {1, 0};
    nanosleep(&ts, NULL);
  }
  return NULL;
}

int main(void) {
  if (sem_init(&sem, 0, 1) != 0) {
    perror("sem_init");
    return 1;
  }

  pthread_t writer;
  pthread_t reader;

  if (pthread_create(&writer, NULL, writer_thread, NULL) != 0) {
    perror("pthread_create writer");
    sem_destroy(&sem);
    return 1;
  }
  if (pthread_create(&reader, NULL, reader_thread, NULL) != 0) {
    perror("pthread_create reader");
    sem_destroy(&sem);
    return 1;
  }

  pthread_join(writer, NULL);
  pthread_join(reader, NULL);

  sem_destroy(&sem);
  return 0;
}
