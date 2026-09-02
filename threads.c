#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>


#define NUMBER_OF_THREAD 100
pthread_mutex_t mutex;
pthread_cond_t condizioneDivisore;
pthread_cond_t condizioneWorker;

int contatore=0;
int threadTerminati = 0;
int fine=0;
int richiestaDivisione=0;


void* contatoreUPnDown(void *);
void* threadDivisore(void *);

int main(int arg, char* argv[])
{
    pthread_t threads[NUMBER_OF_THREAD];
    pthread_t threadDiv;

    pthread_mutex_init(&mutex, NULL);
    pthread_cond_init(&condizioneDivisore, NULL);
    pthread_cond_init(&condizioneWorker, NULL);

    int status, i;

    status = pthread_create(&threadDiv, NULL, threadDivisore, NULL);

    for (i = 0; i < NUMBER_OF_THREAD; i++) {

        status = pthread_create(
            &threads[i],
            NULL,
            contatoreUPnDown,
            (void *)i
        );

        if (status == 0) {
            // NON stampare durante le simulazioni
        } else {
            printf("Errore creazione thread %d\n", i);
            exit(-1);
        }
    }

    for (i = 0; i < NUMBER_OF_THREAD; i++) {
        pthread_join(threads[i], NULL);
    }

    pthread_join(threadDiv, NULL);

    /*
     * 1 = vince il divisore
     * 0 = vincono i sommatori
     */
    printf("WIN=%d\n", contatore % 5 == 0);

    pthread_cond_destroy(&condizioneDivisore);
    pthread_cond_destroy(&condizioneWorker);
    pthread_mutex_destroy(&mutex);

    return 0;
}


void* threadDivisore(void *arg)
{
    pthread_mutex_lock(&mutex);

    while (!fine || richiestaDivisione) {

        while (!richiestaDivisione && !fine) {
            printf("DIVISORE: Attendo venga richiesta divisione\n");
            pthread_cond_wait(&condizioneDivisore, &mutex);
        }

        if (richiestaDivisione) {

            printf("DIVISORE: Divido %d/5=%d\n",
                   contatore, contatore / 5);

            contatore /= 5;

            richiestaDivisione = 0;

            pthread_cond_broadcast(&condizioneWorker);
        }
    }

    printf("DIVISORE: TERMINO\n");

    pthread_mutex_unlock(&mutex);

    return NULL;
}

void* contatoreUPnDown(void *tid)
{
    pthread_mutex_lock(&mutex);
    int tiid = (int)tid;
    // printf("Bella zi! so er thread numero %d!\n", tiid);
    usleep(10000);
    while (richiestaDivisione) {
        printf("%d: DIVISIONE RICHIESTA DA ALTO THREAD, PAUSA\n",tiid);
        pthread_cond_wait(&condizioneWorker, &mutex);
        printf("%d: SEGNALE RICEVUTO RIPRENDO!\n",tiid);

    }
    if (tiid % 2 == 0) {
        contatore += tiid;
    } else {
        contatore -= tiid;
    }

    /* Controllo il multiplo di 5 */
    if (contatore != 0 && contatore % 5 == 0) {

        richiestaDivisione = 1;

        pthread_cond_signal(&condizioneDivisore);

        while (richiestaDivisione) {
            printf("%d: RICHIEDO DIVISIONE, PAUSA\n",tiid);
            pthread_cond_wait(&condizioneWorker, &mutex);
            printf("%d: SEGNALE RICEVUTO RIPRENDO!\n",tiid);

        }
    }

    threadTerminati++;

    if (threadTerminati == NUMBER_OF_THREAD) {
        fine = 1;
        pthread_cond_signal(&condizioneDivisore);
    }

    pthread_mutex_unlock(&mutex);

    return NULL;
}
