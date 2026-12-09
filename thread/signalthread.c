/* signalthread.c 
 * 변경: stdlib.h/unistd.h 추가, 초기화되지 않은 result 대신 NULL 반환 */
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <pthread.h>
#include <signal.h>
#define NUM_THREADS 3
 
pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
sigset_t sigset;
int completed;
 
void *signal_thread(void *arg)
{
    int signal;
    int count = 0;
    while (1) {
        sigwait(&sigset, &signal);          /* SIGINT 를 동기적으로 받음 */
        if (signal == SIGINT) {
            printf("Signal thread: SIGINT %d\n", ++count);
            if (count >= 3) {
                pthread_mutex_lock(&mutex);
                completed = 1;
                pthread_mutex_unlock(&mutex);
                break;
            }
        }
    }
    return arg;
}
 
int main(int argc, char *argv[])
{
    pthread_t tid;
    int arg;
    int status;
 
    if (argc < 2) {
        fprintf(stderr, "Usage: signalthread time(sec)\n");
        exit(1);
    }
    arg = atoi(argv[1]);
    sigemptyset(&sigset);
    sigaddset(&sigset, SIGINT);
    /* 쓰레드 생성 전에 블록 -> 새 쓰레드도 마스크를 물려받아 sigwait 쓰레드만 SIGINT 를 받음 */
    status = pthread_sigmask(SIG_BLOCK, &sigset, NULL);
    if (status != 0) {
        fprintf(stderr, "Set signal mask");
        exit(1);
    }
    /* 쓰레드 생성 */
    status = pthread_create(&tid, NULL, signal_thread, NULL);
    if (status != 0) {
        fprintf(stderr, "Create thread:%d", status);
        exit(1);
    }
    while (1) {
        sleep(arg);
        pthread_mutex_lock(&mutex);
        printf("Main thread: mutex locked\n");
        if (completed) break;
        pthread_mutex_unlock(&mutex);
    }
    pthread_mutex_unlock(&mutex);
    pthread_exit(NULL);
}
