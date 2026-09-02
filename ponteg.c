#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <semaphore.h>
#include <time.h>

#define AUTO 100
#define CAPIENZA_PONTE 3
#define T_MAX 5
#define T_MIN 2
#define LUNGHEZZA_VISUALE 30
#define TICK_MS 150
#define MAX_CODA_VISIVA 15   // quante id mostrare in coda

sem_t ponte;
pthread_mutex_t board_mtx = PTHREAD_MUTEX_INITIALIZER;

typedef struct {
    long id;
    int pos;
} Lane;

Lane lanes[CAPIENZA_PONTE];

// coda di attesa FIFO
long coda_attesa[AUTO];
int coda_head = 0, coda_tail = 0, coda_len = 0;

int completate = 0;
int simulazione_attiva = 1;

void* thread(void* tid);
void* renderer(void* arg);

void coda_enqueue(long id) {
    pthread_mutex_lock(&board_mtx);
    coda_attesa[coda_tail] = id;
    coda_tail = (coda_tail + 1) % AUTO;
    coda_len++;
    pthread_mutex_unlock(&board_mtx);
}

// rimuove uno specifico id dalla coda (non necessariamente in testa,
// perché il semaforo può far passare in ordine diverso da FIFO puro
// se lo scheduling dei thread non rispetta l'ordine di sem_wait)
void coda_remove(long id) {
    pthread_mutex_lock(&board_mtx);
    int found = -1;
    for (int i = 0; i < coda_len; i++) {
        int idx = (coda_head + i) % AUTO;
        if (coda_attesa[idx] == id) { found = i; break; }
    }
    if (found != -1) {
        for (int i = found; i < coda_len - 1; i++) {
            int idx_a = (coda_head + i) % AUTO;
            int idx_b = (coda_head + i + 1) % AUTO;
            coda_attesa[idx_a] = coda_attesa[idx_b];
        }
        coda_len--;
        coda_tail = (coda_head + coda_len) % AUTO;
    }
    pthread_mutex_unlock(&board_mtx);
}

int main(int arg, char* argv[]) {
    srand(time(NULL));
    pthread_t THREAD[AUTO], render_th;
    int status, i;

    for (i = 0; i < CAPIENZA_PONTE; i++) lanes[i].id = -1;

    sem_init(&ponte, 0, CAPIENZA_PONTE);
    pthread_create(&render_th, NULL, renderer, NULL);

    for (i = 0; i < AUTO; i++) {
        status = pthread_create(&THREAD[i], NULL, thread, (void*)(long)i);
        if (status != 0) {
            printf("Errore creazione thread %d\n", i);
            exit(-1);
        }
    }
    for (i = 0; i < AUTO; i++)
        pthread_join(THREAD[i], NULL);

    simulazione_attiva = 0;
    pthread_join(render_th, NULL);

    sem_destroy(&ponte);
    pthread_mutex_destroy(&board_mtx);
    return 0;
}

void* thread(void* tid) {
    long tiid = (long) tid;
    int velocita = rand() % (T_MAX - T_MIN + 1) + T_MIN;

    coda_enqueue(tiid);

    sem_wait(&ponte);

    coda_remove(tiid);

    pthread_mutex_lock(&board_mtx);
    int slot = -1;
    for (int i = 0; i < CAPIENZA_PONTE; i++)
        if (lanes[i].id == -1) { slot = i; break; }
    lanes[slot].id = tiid;
    lanes[slot].pos = 0;
    pthread_mutex_unlock(&board_mtx);

    int total_ticks = (velocita * 1000) / TICK_MS;
    for (int t = 0; t < total_ticks; t++) {
        usleep(TICK_MS * 1000);
        pthread_mutex_lock(&board_mtx);
        lanes[slot].pos = (LUNGHEZZA_VISUALE * (t + 1)) / total_ticks;
        pthread_mutex_unlock(&board_mtx);
    }

    pthread_mutex_lock(&board_mtx);
    lanes[slot].id = -1;
    lanes[slot].pos = 0;
    completate++;
    pthread_mutex_unlock(&board_mtx);

    sem_post(&ponte);
    return NULL;
}

void* renderer(void* arg) {
    char buf[LUNGHEZZA_VISUALE + 4];
    while (simulazione_attiva) {
        pthread_mutex_lock(&board_mtx);
        printf("\033[H\033[J");
        printf("=== PONTE (in coda: %d | completate: %d/%d) ===\n\n", coda_len, completate, AUTO);

        for (int i = 0; i < CAPIENZA_PONTE; i++) {
            for (int c = 0; c < LUNGHEZZA_VISUALE; c++) buf[c] = '.';
            buf[LUNGHEZZA_VISUALE] = '\0';
            if (lanes[i].id != -1) {
                int p = lanes[i].pos;
                if (p >= LUNGHEZZA_VISUALE) p = LUNGHEZZA_VISUALE - 2;
                char num[4];
                snprintf(num, sizeof(num), "%02ld", lanes[i].id);
                buf[p] = num[0];
                buf[p+1] = num[1];
            }
            printf("corsia %d: [%s]\n", i, buf);
        }

        printf("\nin attesa: [ ");
        int mostrate = coda_len < MAX_CODA_VISIVA ? coda_len : MAX_CODA_VISIVA;
        for (int i = 0; i < mostrate; i++) {
            int idx = (coda_head + i) % AUTO;
            printf("%02ld ", coda_attesa[idx]);
        }
        if (coda_len > MAX_CODA_VISIVA) printf("... (+%d)", coda_len - MAX_CODA_VISIVA);
        printf("]\n");

        fflush(stdout);
        pthread_mutex_unlock(&board_mtx);
        usleep(TICK_MS * 1000);
    }
    return NULL;
}