#include <pthread.h>
#include <stdio.h>
#include <sys/resource.h>
#include <time.h>
#include <unistd.h>

#ifndef M
#define M 1000000
#endif

#define DEPOSITORS  5
#define WITHDRAWERS 5

long long balance = 0;
pthread_spinlock_t lock;

void *deposit(void *arg) {
    (void)arg;
    for (int i = 0; i < M; i++) {
        pthread_spin_lock(&lock);
        balance++;
#ifdef LONG_CS
        usleep(100);
#endif
        pthread_spin_unlock(&lock);
    }
    return NULL;
}

void *withdraw(void *arg) {
    (void)arg;
    for (int i = 0; i < M; i++) {
        pthread_spin_lock(&lock);
        balance--;
#ifdef LONG_CS
        usleep(100);
#endif
        pthread_spin_unlock(&lock);
    }
    return NULL;
}

int main(void) {
    pthread_t threads[DEPOSITORS + WITHDRAWERS];
    int i = 0;
    struct timespec start, end;
    struct rusage usage;

    pthread_spin_init(&lock, PTHREAD_PROCESS_PRIVATE);

#ifdef LONG_CS
    printf("Mode: spinlock, LONG critical section, M = %d\n", M);
#else
    printf("Mode: spinlock, SHORT critical section, M = %d\n", M);
#endif

    clock_gettime(CLOCK_MONOTONIC, &start);

    for (int t = 0; t < DEPOSITORS; t++) {
        if (pthread_create(&threads[i++], NULL, deposit, NULL) != 0) {
            fprintf(stderr, "pthread_create failed\n");
            return 1;
        }
    }

    for (int t = 0; t < WITHDRAWERS; t++) {
        if (pthread_create(&threads[i++], NULL, withdraw, NULL) != 0) {
            fprintf(stderr, "pthread_create failed\n");
            return 1;
        }
    }

    for (int t = 0; t < i; t++) {
        pthread_join(threads[t], NULL);
    }

    clock_gettime(CLOCK_MONOTONIC, &end);
    getrusage(RUSAGE_SELF, &usage);

    pthread_spin_destroy(&lock);

    double real = (end.tv_sec - start.tv_sec) + (end.tv_nsec - start.tv_nsec) / 1e9;
    double user = usage.ru_utime.tv_sec + usage.ru_utime.tv_usec / 1e6;
    double sys  = usage.ru_stime.tv_sec + usage.ru_stime.tv_usec / 1e6;

    printf("The balance is: %lld\n", balance);
    printf("real: %.3f s\n", real);
    printf("user: %.3f s\n", user);
    printf("sys:  %.3f s\n", sys);
    printf("The application is finished!\n");
    return 0;
}
