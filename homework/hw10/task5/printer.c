#include <stdio.h>
#include <stdint.h>
#include <pthread.h>
#include <semaphore.h>
#include <unistd.h>

#ifndef K
#define K 3
#endif

#define N 10

sem_t printers;
pthread_mutex_t count_mutex;
int active = 0;
int max_active = 0;

void *print_job(void *args) {
    int id = (int)(intptr_t)args;

    if (sem_wait(&printers) == -1) {
        perror("sem_wait");
        return NULL;
    }

    pthread_mutex_lock(&count_mutex);
    active++;
    if (active > max_active) {
        max_active = active;
    }
    printf("Thread %d is printing...   (printing now: %d)\n", id, active);
    pthread_mutex_unlock(&count_mutex);

    usleep(200000);

    pthread_mutex_lock(&count_mutex);
    active--;
    printf("Thread %d finished         (printing now: %d)\n", id, active);
    pthread_mutex_unlock(&count_mutex);

    if (sem_post(&printers) == -1) {
        perror("sem_post");
        return NULL;
    }

    return NULL;
}

int main(void) {
    pthread_t threads[N];

    if (sem_init(&printers, 0, K) == -1) {
        perror("sem_init");
        return 1;
    }
    pthread_mutex_init(&count_mutex, NULL);

    printf("%d print jobs, %d printers\n", N, K);

    for (int t = 0; t < N; t++) {
        if (pthread_create(&threads[t], NULL, print_job, (void *)(intptr_t)t) != 0) {
            fprintf(stderr, "pthread_create failed\n");
            return 1;
        }
    }

    for (int t = 0; t < N; t++) {
        pthread_join(threads[t], NULL);
    }

    printf("Maximum printing at the same time: %d (limit K = %d)\n", max_active, K);

    sem_destroy(&printers);
    pthread_mutex_destroy(&count_mutex);

    return 0;
}
