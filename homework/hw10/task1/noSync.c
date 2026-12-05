#include <pthread.h>
#include <stdint.h>
#include <stdio.h>

#define N 4
#define M 1000000
long long counter = 0;

void *thread(void *arg) {
    int id = (int)(intptr_t)arg;
    printf("I am thread number %d\n", id);
    printf("I am incrementing counter. Thread #%d\n", id);
    for(int i = 0; i < M; i++) {
    	counter++;
    }
    printf("Counter is equal to %lld\n", counter);
    return NULL;
}

int main(void) {
    pthread_t threads[N];

    for (int i = 0; i < N; i++) {
        if (pthread_create(&threads[i], NULL, thread, (void *)(intptr_t)i) != 0) {
            fprintf(stderr, "pthread_create failed\n");
            return 1;
        }
    }

    for (int i = 0; i < N; i++) {
        pthread_join(threads[i], NULL);
    }

    printf("The application is finished!\n");
    return 0;
}
