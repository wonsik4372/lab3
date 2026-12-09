/* syncthread.c - 강의자료 10장 p.22 예제 (동기화 없이 공유 변수 증가 -> 경쟁 상태) */
#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#define NUM_THREADS 10
#define INCREMENTS_PER_THREAD 1000000
 
int counter;
 
void *sync_thread(void *arg)
{
    int i = 0;
    for (i = 0; i < INCREMENTS_PER_THREAD; i++)
        counter += 1;           /* mov / add / mov 세 명령 -> 원자적이지 않음 */
    return 0;
}
 
int main(void)
{
    pthread_t tid[NUM_THREADS];
    int i, status;
    void *result;
 
    for (i = 0; i < NUM_THREADS; i++) {
        status = pthread_create(&tid[i], NULL, sync_thread, (void *)0);
        if (status != 0) {
            fprintf(stderr, "Create thread %d: %d", i, status);
            exit(1);
        }
    }
    for (i = 0; i < NUM_THREADS; i++) {
        status = pthread_join(tid[i], &result);
        if (status != 0) {
            fprintf(stderr, "Join thread %d: %d", i, status);
            exit(1);
        }
    }
    printf("counter is %d\n", counter);
    return 0;
}
