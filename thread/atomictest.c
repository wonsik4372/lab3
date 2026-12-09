/* atomictest.c
 * 변경:  ATOMIC_VAR_INIT(C17 에서 폐기 예정) 대신 = 0 사용 */
#include <stdio.h>
#include <pthread.h>
#include <stdatomic.h>
#define NUM_THREADS 10
#define INCREMENTS_PER_THREAD 1000000
 
// 원자적 정수 선언 및 초기화
atomic_int counter = 0;
 
void *worker(void *arg)
{
    for (int i = 0; i < INCREMENTS_PER_THREAD; i++) {
        // 원자적으로 1 증가 (기본 메모리 오더: seq_cst)
        atomic_fetch_add(&counter, 1);
    }
    return NULL;
}
 
int main(void)
{
    pthread_t threads[NUM_THREADS];
    // 스레드 생성
    for (int i = 0; i < NUM_THREADS; i++)
        pthread_create(&threads[i], NULL, worker, NULL);
    // 모든 스레드가 종료될 때까지 대기
    for (int i = 0; i < NUM_THREADS; i++)
        pthread_join(threads[i], NULL);
    // 원자적으로 값 읽기
    int final_value = atomic_load(&counter);
    printf("예상 값: %d\n", NUM_THREADS * INCREMENTS_PER_THREAD);
    printf("실제 결과: %d\n", final_value);
    return 0;
}
