/* attrthread.c
 * 변경: stdlib.h 추가 */
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
 
void *attr_thread1(void *arg)
{
    printf("Thread 1\n");
    sleep(1);
    return (void *)1;
}
 
void *attr_thread2(void *arg)
{
    printf("Thread 2\n");
    sleep(1);
    return (void *)2;
}
 
int main(void)
{
    pthread_attr_t attr;
    pthread_t tid1, tid2;
    int status, st1, st2;
    void *result1 = NULL;
    void *result2 = NULL;
 
    pthread_attr_init(&attr);
    status = pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_JOINABLE);
    if (status != 0) { fprintf(stderr, "Setdetachstate\n"); exit(1); }
    pthread_create(&tid1, &attr, attr_thread1, NULL);
 
    status = pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED);
    if (status != 0) { fprintf(stderr, "Setdetachstate\n"); exit(1); }
    pthread_create(&tid2, &attr, attr_thread2, NULL);
    pthread_attr_destroy(&attr);
 
    st2 = pthread_join(tid2, &result2);     /* 아직 실행 중인 detached → EINVAL */
    st1 = pthread_join(tid1, &result1);
    printf("join1 = %d, res1 = %p\n", st1, result1);
    printf("join2 = %d (%s), res2 = %p\n", st2, strerror(st2), result2);
    return result1 != (void *)1;
}

