/* mprocess_server.c */
#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <sys/wait.h>
#define MYPORT 3490             /* 사용자가 접속할 포트 번호 */
#define BACKLOG 10              /* 대기 중인 연결 요청 큐의 최대 길이 */

int main(void)
{
    int sockfd, new_fd, opt = 1;            /* sockfd: 연결 대기용, new_fd: 새 연결용 */
    struct sockaddr_in my_addr;             /* 내 주소 정보 */
    struct sockaddr_in their_addr;          /* 접속한 상대방의 주소 정보 */
    socklen_t sin_size;

    if ((sockfd = socket(AF_INET, SOCK_STREAM, 0)) == -1) {
        perror("socket");
        exit(1);
    }
    setsockopt(sockfd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    my_addr.sin_family = AF_INET;           /* 호스트 바이트 순서 */
    my_addr.sin_port = htons(MYPORT);       /* short, 네트워크 바이트 순서 */
    my_addr.sin_addr.s_addr = INADDR_ANY;   /* 내 IP 주소를 자동으로 채움 */
    memset(&(my_addr.sin_zero), 0, 8);      /* 구조체의 나머지 부분을 0으로 채움 */
    if (bind(sockfd, (struct sockaddr *)&my_addr, sizeof(struct sockaddr)) == -1) {
        perror("bind");
        exit(1);
    }
    if (listen(sockfd, BACKLOG) == -1) {
        perror("listen");
        exit(1);
    }
    setvbuf(stdout, NULL, _IOLBF, 0);
    while (1) {                             /* 메인 accept() 루프 */
        sin_size = sizeof(struct sockaddr_in);
        if ((new_fd = accept(sockfd, (struct sockaddr *)&their_addr, &sin_size)) == -1) {
            perror("accept");
            continue;
        }
        printf("server: got connection from %s\n", inet_ntoa(their_addr.sin_addr));
        pid_t pid = fork();
        if (pid == 0) {                     /* 자식 프로세스 */
            close(sockfd);                  /* 자식은 listen 소켓이 필요 없음 */
            char msg[64];
            int n = snprintf(msg, sizeof(msg), "Hello, world! (child pid %d)\n", getpid());
            if (send(new_fd, msg, n, 0) == -1)
                perror("send");
            close(new_fd);
            exit(0);
        }
        close(new_fd);                      /* 부모는 이 소켓이 필요 없음 */
        while (waitpid(-1, NULL, WNOHANG) > 0);   /* 종료된 자식 프로세스 정리 */
    }
}