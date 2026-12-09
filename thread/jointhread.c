/* jointhread.c
 * 변경: intptr_t 변환, stdlib.h 추가 */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <pthread.h>
 
void *join_thread(void *arg)
{
    pthread_exit(arg);      /* return arg; 와 같음 */
}
 
int main(int argc, char *argv[])
{
    pthread_t tid;
    int arg, status;
    void *result;
 
    if (argc < 2) {
        fprintf(stderr, "Usage: jointhread <number>\n");
        exit(1);
    }
    arg = atoi(argv[1]);
    /* 쓰레드 생성 */
    status = pthread_create(&tid, NULL, join_thread, (void *)(intptr_t)arg);
    if (status != 0) {
        fprintf(stderr, "Create thread: %d", status);
        exit(1);
    }
    status = pthread_join(tid, &result);
    if (status != 0) {
        fprintf(stderr, "Join thread: %d", status);
        exit(1);
    }
    return (int)(intptr_t)result;   /* 쓰레드 반환값을 종료 코드로 */
}
