/* cancelthread.c
 * 변경: unistd.h/stdlib.h 추가, PTHREAD_CANCELED 여부 출력 추가 */
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <pthread.h>
 
void *cancel_thread(void *arg)
{
    int i, state;
 
    for (i = 0;; i++) {
        /* disables cancelability */
        pthread_setcancelstate(PTHREAD_CANCEL_DISABLE, &state);
        printf("Thread: cancel state disabled\n");
        sleep(1);
        /* restores cancelability */
        pthread_setcancelstate(state, &state);
        printf("Thread: cancel state restored\n");
        if (i % 5 == 0)
            pthread_testcancel();       /* 취소 지점 */
    }
    return arg;
}
 
int main(int argc, char *argv[])
{
    pthread_t tid;
    int arg, status;
    void *result;
 
    if (argc < 2) {
        fprintf(stderr, "Usage: cancelthread time(sec)\n");
        exit(1);
    }
    /* 쓰레드 생성 */
    status = pthread_create(&tid, NULL, cancel_thread, NULL);
    if (status != 0) {
        fprintf(stderr, "Create thread: %d", status);
        exit(1);
    }
    arg = atoi(argv[1]);
    sleep(arg);
    status = pthread_cancel(tid);
    if (status != 0) {
        fprintf(stderr, "Cancel thread: %d", status);
        exit(1);
    }
    status = pthread_join(tid, &result);
    if (status != 0) {
        fprintf(stderr, "Join thread: %d", status);
        exit(1);
    }
    printf("main: result %s PTHREAD_CANCELED\n", result == PTHREAD_CANCELED ? "==" : "!=");
    return 0;
}
