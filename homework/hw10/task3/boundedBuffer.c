#include <stdio.h>
#include <pthread.h>
#include <semaphore.h>
#include <unistd.h>
#include <stdint.h>


#define BUFFER_SIZE 8
#define P 5
#define K 8
#define C 8
int buffer[BUFFER_SIZE];
int in_pos = 0;
int out_pos = 0;
sem_t empty_slots;
sem_t full_slots;
pthread_mutex_t buffer_mutex;

void *producer() {
    for (int i = 0; i < K; i++) {
        if (sem_wait(&empty_slots) == -1) {
            perror("sem_wait(empty_slots)");
            return NULL;
        }

        int ret = pthread_mutex_lock(&buffer_mutex);
        if (ret != 0) {
            fprintf(stderr, "pthread_mutex_lock failed: %d\n", ret);
            return NULL;
        }

        buffer[in_pos] = 3;
	printf("Producer wrote to %d from slot %d\n", 3, in_pos);
	in_pos = (in_pos + 1) % BUFFER_SIZE;

        ret = pthread_mutex_unlock(&buffer_mutex);
        if (ret != 0) {
            fprintf(stderr, "pthread_mutex_unlock failed: %d\n", ret);
            return NULL;
        }

        if (sem_post(&full_slots) == -1) {
            perror("sem_post(full_slots)");
            return NULL;
        }
    }

    return NULL;
}

void *consumer() {
    for (int i = 0; i < (P * K) / C; i++) {
        if (sem_wait(&full_slots) == -1) {
            perror("sem_wait(full_slots)");
            return NULL;
        }

        int ret = pthread_mutex_lock(&buffer_mutex);
        if (ret != 0) {
            fprintf(stderr, "pthread_mutex_lock failed: %d\n", ret);
            return NULL;
        }

        int item = buffer[out_pos];
        printf("Consumer read %d from slot %d\n", item, out_pos);
        out_pos = (out_pos + 1) % BUFFER_SIZE;

        ret = pthread_mutex_unlock(&buffer_mutex);
        if (ret != 0) {
            fprintf(stderr, "pthread_mutex_unlock failed: %d\n", ret);
            return NULL;
        }

        if (sem_post(&empty_slots) == -1) {
            perror("sem_post(empty_slots)");
            return NULL;
        }
    }

    return NULL;
}

int main() {
        sem_init(&empty_slots, 0, BUFFER_SIZE); 
        sem_init(&full_slots, 0, 0);            
        pthread_mutex_init(&buffer_mutex, NULL);
        pthread_t threads[P + C];
        int index = 0;

        for(int i = 0; i < P; i ++) {
            if(pthread_create(&threads[index], NULL, producer, NULL) != 0) {
                perror("threads");
                return 1;
            }
            index++;
        }

        for(int i = 0; i < C; i ++) {
            if(pthread_create(&threads[index], NULL, consumer, NULL) != 0) {
                perror("threads");
                return 1;
            }
            index++;
        }


        for (int t = 0; t < index; t++){
            pthread_join(threads[t], NULL);
        }
        

        printf("Done: %d items produced and consumed\n", P * K);

        sem_destroy(&empty_slots);
        sem_destroy(&full_slots);
        pthread_mutex_destroy(&buffer_mutex);

        return 0;
}
