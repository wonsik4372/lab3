/* selectserver.c */
#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/select.h>
#include <arpa/inet.h>
#include <unistd.h>
#define PORT 3490               /* 기본 포트 번호 */
#define QLEN 6                  /* 요청 대기 큐의 크기 */

int main(void)
{
    struct sockaddr_in server_addr;
    int sockfd, new_fd, opt = 1;    /* sockfd: 연결 대기용, new_fd: 새 연결용 */
    struct sockaddr_in cad;         /* 클라이언트 주소를 저장할 구조체 */
    socklen_t alen;                 /* 주소 구조체의 길이 */
    fd_set readfds, activefds;      /* 읽기 대상 디스크립터 집합 */
    int i, maxfd = 0, numbytes;
    char buf[100];

    if ((sockfd = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
        perror("socket() failed");
        exit(1);
    }
    setsockopt(sockfd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(PORT);
    server_addr.sin_addr.s_addr = htonl(INADDR_ANY);
    if (bind(sockfd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("bind() failed");
        exit(1);
    }
    if (listen(sockfd, QLEN) < 0) {     /* 요청 대기 큐의 크기 지정 */
        fprintf(stderr, "listen failed\n");
        exit(1);
    }
    alen = sizeof(cad);
    /* 활성 소켓 집합을 초기화 */
    FD_ZERO(&activefds);
    FD_SET(sockfd, &activefds);
    maxfd = sockfd;

    setvbuf(stdout, NULL, _IOLBF, 0);
    fprintf(stderr, "Server up and running.\n");
    while (1) {                         /* 메인 서버 루프 - 요청 수락 및 처리 */
        printf("SERVER: Waiting for contact ..., %d\n", maxfd);
        /* 활성 소켓 중 하나 이상에 입력이 도착할 때까지 블록 */
        readfds = activefds;            /* select 가 집합을 바꾸므로 매번 복사 */
        if (select(maxfd + 1, &readfds, NULL, NULL, NULL) < 0) {
            perror("select");
            exit(EXIT_FAILURE);
        }
        /* 입력이 도착한 모든 소켓을 처리 */
        for (i = 0; i <= maxfd; ++i) {
            if (!FD_ISSET(i, &readfds))
                continue;
            if (i == sockfd) {          /* 새 연결 요청 */
                if ((new_fd = accept(sockfd, (struct sockaddr *)&cad, &alen)) < 0) {
                    fprintf(stderr, "accept failed\n");
                    exit(1);
                }
                FD_SET(new_fd, &activefds);     /* 새 소켓을 활성 집합에 추가 */
                printf("set\n");
                if (new_fd > maxfd)
                    maxfd = new_fd;
            } else {                    /* 이미 연결된 소켓에 데이터가 도착 */
                if ((numbytes = recv(i, buf, sizeof(buf) - 1, 0)) > 0) {
                    buf[numbytes] = '\0';
                    if (send(i, buf, numbytes, 0) == -1)
                        perror("send");
                }
                close(i);
                FD_CLR(i, &activefds);
            }
        }
    }
}
