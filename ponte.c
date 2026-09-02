
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <semaphore.h>
#define AUTO 100
#define CAPIENZA_PONTE 3
#define T_MAX 5
#define T_MIN 2

sem_t ponte;

void* thread(void* tid);

int main(int arg,char* argv[]){
    srand(time(NULL));
    pthread_t THREAD[AUTO];
    int status, i;

    sem_init(&ponte, 0, 3);
    for (i = 0; i < AUTO; i++) {

        status = pthread_create(
            &THREAD[i],
            NULL,
            thread,
            (void *)i
        );

        if (status == 0) {
            // NON stampare durante le simulazioni
        } else {
            printf("Errore creazione thread %d\n", i);
            exit(-1);
        }
    }
    for (i = 0; i < AUTO; i++) {
        pthread_join(THREAD[i], NULL);
    }
    sem_destroy(&ponte);
}

void* thread(void* tid){
    long tiid=(long) tid;
    int velocita=rand() % (T_MAX - T_MIN + 1) + T_MIN;
    printf("arriva auto %ld\n",tiid);
    sem_wait(&ponte);
    printf("%ld: Entro nel ponte\n",tiid);
    sleep(velocita);
    printf("%ld: Esco dal ponte\n",tiid);
    sem_post(&ponte);
}