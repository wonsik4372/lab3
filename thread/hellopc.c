/* hellopc.c - 부모/자식 쓰레드가 1초마다 번갈아 메시지 출력 (Lab3 실습 4)
 *
 * 하나의 이진 플래그(turn)와 뮤텍스 1개, 조건변수 1개만 사용함
 *   turn == PARENT : 부모(main) 쓰레드 차례 -> "hello child" 출력
 *   turn == CHILD  : 자식 쓰레드 차례       -> "hello parent" 출력
 * 강의자료 10장 p.36 의 조건변수 Wait/Signal 동작 패턴
 *   (Lock -> while(술어 거짓) Wait -> 작업 -> 상태 변경 -> Signal -> Unlock) 을 그대로 따름
 *
 * 사용법: ./hellopc [반복 횟수]   (기본 5, 0 이면 Ctrl-C 까지 무한) */
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <time.h>
#include <pthread.h>
 
enum { PARENT = 0, CHILD = 1 };
 
pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t  cond  = PTHREAD_COND_INITIALIZER;
int turn = PARENT;                  /* 이진 플래그: 부모가 먼저 시작 */
int count;                          /* 각 쓰레드가 출력할 횟수 */
 
static void stamp(const char *who, const char *msg)
{
    struct timespec ts;
    clock_gettime(CLOCK_REALTIME, &ts);
    struct tm tm;
    localtime_r(&ts.tv_sec, &tm);
    printf("%02d:%02d:%02d.%03ld  %-6s : %s\n", tm.tm_hour, tm.tm_min, tm.tm_sec,
           ts.tv_nsec / 1000000, who, msg);
}
 
/* me 차례를 기다렸다가 출력하고, 1초 쉰 뒤 상대에게 차례를 넘김 */
static void take_turn(int me, const char *who, const char *msg)
{
    pthread_mutex_lock(&mutex);
    while (turn != me)                          /* 술어: 내 차례인가? */
        pthread_cond_wait(&cond, &mutex);       /* unlock-and-wait (원자적) */
    pthread_mutex_unlock(&mutex);
 
    stamp(who, msg);
    sleep(1);                                   /* 1초 간격 */
 
    pthread_mutex_lock(&mutex);
    turn = !me;                                 /* 플래그 반전 -> 상대 차례 */
    pthread_cond_signal(&cond);                 /* 기다리는 상대 쓰레드를 깨움 */
    pthread_mutex_unlock(&mutex);
}
 
void *child_thread(void *arg)
{
    for (int i = 0; count == 0 || i < count; i++)
        take_turn(CHILD, "child", "hello parent");
    return NULL;
}
 
int main(int argc, char *argv[])
{
    pthread_t tid;
    int status;
 
    count = argc > 1 ? atoi(argv[1]) : 5;
    setvbuf(stdout, NULL, _IOLBF, 0);
    status = pthread_create(&tid, NULL, child_thread, NULL);
    if (status != 0) {
        fprintf(stderr, "Create thread: %d\n", status);
        exit(1);
    }
    for (int i = 0; count == 0 || i < count; i++)
        take_turn(PARENT, "parent", "hello child");
 
    pthread_join(tid, NULL);
    pthread_mutex_destroy(&mutex);
    pthread_cond_destroy(&cond);
    return 0;
}
