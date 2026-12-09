/* hellothreads.c 
 * 변경: int <-> void* 변환을 intptr_t 로 명시 (64비트 경고 제거), stdlib.h 추가 */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <pthread.h>
#define NUM_THREADS 3
 
void *hello_thread(void *arg)
{
    printf("Thread %d: Hello, World!\n", (int)(intptr_t)arg);
    return arg;
}
 
int main(void)
{
    pthread_t tid[NUM_THREADS];
    int i, status;
 
    /* 쓰레드 생성 */
    for (i = 0; i < NUM_THREADS; i++) {
        status = pthread_create(&tid[i], NULL, hello_thread, (void *)(intptr_t)i);
        if (status != 0) {
            fprintf(stderr, "Create thread %d: %d", i, status);
            exit(1);
        }
    }
    pthread_exit(NULL);
}
