#include <stdio.h>
#include <stdint.h>
#include <pthread.h>
#include <semaphore.h>
#include <unistd.h>

#define N 10

sem_t sem[3];

void *thread(void *args) {
    char threadName = (char)(intptr_t)args;
    int me = threadName - 'A';
    int next = (me + 1) % 3;

    for (int i = 0; i < N; i++) {
        if (sem_wait(&sem[me]) == -1) {
            perror("sem_wait");
            return NULL;
        }

        printf("%c %d\n", threadName, i);

        if (sem_post(&sem[next]) == -1) {
            perror("sem_post");
            return NULL;
        }
    }

    return NULL;
}

int main(void) {
    pthread_t threads[3];
    char names[3] = {'A', 'B', 'C'};

    for (int t = 0; t < 3; t++) {
        if (sem_init(&sem[t], 0, t == 0 ? 1 : 0) == -1) {
            perror("sem_init");
            return 1;
        }
    }

    for (int t = 0; t < 3; t++) {
        if (pthread_create(&threads[t], NULL, thread, (void *)(intptr_t)names[t]) != 0) {
            fprintf(stderr, "pthread_create failed\n");
            return 1;
        }
    }

    for (int t = 0; t < 3; t++) {
        pthread_join(threads[t], NULL);
    }

    printf("Done\n");

    for (int t = 0; t < 3; t++) {
        sem_destroy(&sem[t]);
    }

    return 0;
}
