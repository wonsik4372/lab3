/* chat_client.c */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <netdb.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <netinet/in.h>
 
#define BUF_SIZE 1024
 
int main(int argc, char *argv[])
{
    int sock, n;
    char buf[BUF_SIZE];
    struct hostent *he;
    struct sockaddr_in serv_addr;
    fd_set readfds;
 
    if (argc != 4) {
        fprintf(stderr, "usage: %s <host> <port> <name>\n", argv[0]);
        exit(1);
    }
    if ((he = gethostbyname(argv[1])) == NULL) {
        herror("gethostbyname");
        exit(1);
    }
    if ((sock = socket(AF_INET, SOCK_STREAM, 0)) == -1) {
        perror("socket");
        exit(1);
    }
    memset(&serv_addr, 0, sizeof(serv_addr));
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(atoi(argv[2]));
    serv_addr.sin_addr = *((struct in_addr *)he->h_addr_list[0]);
    if (connect(sock, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) == -1) {
        perror("connect");
        exit(1);
    }
    n = snprintf(buf, sizeof(buf), "%s\n", argv[3]);     /* 첫 줄 = 대화명 */
    write(sock, buf, n);
    printf("서버에 연결됨. 메시지를 입력하세요 (/who 접속자, /quit 종료)\n");
    fflush(stdout);
 
    while (1) {
        FD_ZERO(&readfds);
        FD_SET(STDIN_FILENO, &readfds);
        FD_SET(sock, &readfds);
        if (select(sock + 1, &readfds, NULL, NULL, NULL) < 0) {
            perror("select");
            break;
        }
        if (FD_ISSET(sock, &readfds)) {              /* 서버 -> 화면 */
            if ((n = read(sock, buf, sizeof(buf))) <= 0) {
                printf("서버와의 연결이 끊어졌습니다\n");
                break;
            }
            write(STDOUT_FILENO, buf, n);
        }
        if (FD_ISSET(STDIN_FILENO, &readfds)) {      /* 키보드 -> 서버 */
            if ((n = read(STDIN_FILENO, buf, sizeof(buf))) <= 0) {   /* Ctrl-D */
                write(sock, "/quit\n", 6);
                break;
            }
            write(sock, buf, n);
            if (strncmp(buf, "/quit", 5) == 0)
                break;
        }
    }
    close(sock);
    return 0;
}
