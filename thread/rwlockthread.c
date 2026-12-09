/* rwlockthread.c 
 * 읽기 쓰레드 3개는 동시에 table 을 읽고, 쓰기 쓰레드 1개는 배타적으로 갱신함 */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <unistd.h>
#include <pthread.h>
#define NUM_READERS 3
 
pthread_rwlock_t rwlock = PTHREAD_RWLOCK_INITIALIZER;
int table[2] = {0, 0};          /* 항상 table[0] == table[1] 이어야 함 */
 
void *reader_thread(void *arg)
{
    int id = (int)(intptr_t)arg, i;
    for (i = 0; i < 3; i++) {
        pthread_rwlock_rdlock(&rwlock);         /* 공유 읽기 접근 */
        printf("reader %d: table = {%d, %d}\n", id, table[0], table[1]);
        usleep(100000);                         /* 읽는 동안 다른 reader 도 들어올 수 있음 */
        pthread_rwlock_unlock(&rwlock);
        usleep(50000);
    }
    return NULL;
}
 
void *writer_thread(void *arg)
{
    int i;
    for (i = 1; i <= 2; i++) {
        pthread_rwlock_wrlock(&rwlock);         /* 배타적 쓰기 접근 */
        table[0] = i * 10;
        usleep(100000);                         /* 이 사이에 reader 가 보면 값이 어긋남 */
        table[1] = i * 10;
        printf("writer  : table <- {%d, %d}\n", table[0], table[1]);
        pthread_rwlock_unlock(&rwlock);
        usleep(150000);
    }
    return arg;
}
 
int main(void)
{
    pthread_t rtid[NUM_READERS], wtid;
    int i, status;
 
    for (i = 0; i < NUM_READERS; i++) {
        status = pthread_create(&rtid[i], NULL, reader_thread, (void *)(intptr_t)i);
        if (status != 0) { fprintf(stderr, "Create reader %d: %d\n", i, status); exit(1); }
    }
    status = pthread_create(&wtid, NULL, writer_thread, NULL);
    if (status != 0) { fprintf(stderr, "Create writer: %d\n", status); exit(1); }
 
    for (i = 0; i < NUM_READERS; i++)
        pthread_join(rtid[i], NULL);
    pthread_join(wtid, NULL);
    pthread_rwlock_destroy(&rwlock);
    return 0;
}
