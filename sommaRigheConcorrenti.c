#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#define N 100
#define M 3000
pthread_mutex_t mutex=PTHREAD_MUTEX_INITIALIZER;
int tot=0;
int mat[N][M];
int finiti=0;

void* sommarighe(void* arg);
void* stampaTOT(void* arg);
int main(int arg,char* argv[]){
    pthread_t pari,disp,printer;
    srand(time(NULL));
    for(int i=0;i<N;i++){
        for(int j=0;j<M;j++){
            mat[i][j]=rand()%256;
        }
    }
    pthread_create(&pari,NULL,sommarighe,(void*)(long)0);
    pthread_create(&disp,NULL,sommarighe,(void*)(long)1);
    pthread_create(&printer,NULL,stampaTOT,NULL);
    pthread_join(printer,NULL);
    pthread_join(pari,NULL);
    pthread_join(disp,NULL);
    printf("TOTALE FINALE: %d\n",tot);
}

void* sommarighe(void* arg){
    int parita=(long)arg;
    for(int i=0;i<N;i++){
        if(i%2==parita){
            for(int j=0;j<M;j++){
                pthread_mutex_lock(&mutex);
                tot+=mat[i][j];
                pthread_mutex_unlock(&mutex);
            }
        }
    }
    pthread_mutex_lock(&mutex);
        finiti++;
    pthread_mutex_unlock(&mutex);

}

void* stampaTOT(void* arg){
    while(1){    
        pthread_mutex_lock(&mutex);
        printf("il totale e` %d\n",tot);
        if(finiti==2){
            pthread_mutex_unlock(&mutex);
            return 0;
        }
        pthread_mutex_unlock(&mutex);
 
    }
}