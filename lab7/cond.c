#define _GNU_SOURCE

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <unistd.h>

#define NUM_READERS 10
#define BUFFER_SIZE 256

pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t cond = PTHREAD_COND_INITIALIZER;
char shared_buffer[BUFFER_SIZE] = "0";
unsigned long record_counter = 0;

void* writer_thread(void* arg) {
  (void)arg;
  while (1) {
    pthread_mutex_lock(&mutex);
    record_counter++;
    snprintf(shared_buffer, BUFFER_SIZE, "Record %lu", record_counter);
    printf("writer wrote: %s\n", shared_buffer);
    pthread_cond_broadcast(&cond);
    pthread_mutex_unlock(&mutex);
    sleep(1);
  }
  return NULL;
}

void* reader_thread(void* arg) {
  int id = *(int*)arg;
  free(arg);
  unsigned long last_seen = 0;

  while (1) {
    char local_buf[BUFFER_SIZE];
    pthread_mutex_lock(&mutex);
    while (record_counter == last_seen) {
      pthread_cond_wait(&cond, &mutex);
    }
    snprintf(local_buf, sizeof(local_buf), "%s", shared_buffer);
    last_seen = record_counter;
    pthread_mutex_unlock(&mutex);

    printf("Reader %2d | TID: %lu | Buffer: \"%s\"\n", id, (unsigned long)pthread_self(), local_buf);
    fflush(stdout);
  }
  return NULL;
}

int main(void) {
  pthread_t writer;
  pthread_t readers[NUM_READERS];

  if (pthread_create(&writer, NULL, writer_thread, NULL) != 0) {
    perror("pthread_create writer");
    return 1;
  }

  for (int i = 0; i < NUM_READERS; i++) {
    int *id = malloc(sizeof(int));
    *id = i + 1;
    if (pthread_create(&readers[i], NULL, reader_thread, id) != 0) {
      perror("pthread_create reader");
      return 1;
    }
  }

  pthread_join(writer, NULL);
  for (int i = 0; i < NUM_READERS; i++) {
    pthread_join(readers[i], NULL);
  }

  pthread_mutex_destroy(&mutex);
  pthread_cond_destroy(&cond);
  return 0;
}
