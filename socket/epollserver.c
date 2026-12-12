/* epollserver.c */
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <sys/epoll.h>
#define PORT 3490               /* port number */
#define QLEN 6                  /* size of request queue */
#define EPOLL_SIZE 128
#define BUF_SIZE 128
#define MAX_CLNT 4
 
void handle_clnt(int epfd, int sockfd);
void send_msg(char *msg, int len);
int client_count = 0;
int client_socks[MAX_CLNT];
 
int main(void)
{
    int i, server_sock, client_sock, option = 1;
    struct sockaddr_in server_addr, client_addr;
    socklen_t alen;
    struct epoll_event event, *ep_events;
    int epfd, event_cnt = 0;
 
    if ((server_sock = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
        perror("socket() failed");
        exit(1);
    }
    setsockopt(server_sock, SOL_SOCKET, SO_REUSEADDR, &option, sizeof(option));
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(PORT);
    server_addr.sin_addr.s_addr = htonl(INADDR_ANY);
    if (bind(server_sock, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("bind() failed");
        exit(1);
    }
    if (listen(server_sock, QLEN) < 0) {
        fprintf(stderr, "listen failed\n");
        exit(1);
    }
    epfd = epoll_create(EPOLL_SIZE);                /* epoll 인스턴스 생성 */
    ep_events = malloc(sizeof(struct epoll_event) * EPOLL_SIZE);
    event.events = EPOLLIN;
    event.data.fd = server_sock;
    epoll_ctl(epfd, EPOLL_CTL_ADD, server_sock, &event);   /* 감시 대상 등록 */
 
    setvbuf(stdout, NULL, _IOLBF, 0);
    fprintf(stderr, "Server up and running.\n");
    while (1) {
        event_cnt = epoll_wait(epfd, ep_events, EPOLL_SIZE, -1);  /* 이벤트가 생긴 fd 만 반환 */
        if (event_cnt == -1) {
            fprintf(stderr, "epoll_wait() error!\n");
            continue;
        }
        for (i = 0; i < event_cnt; i++) {
            if (ep_events[i].data.fd == server_sock) {
                alen = sizeof(client_addr);
                if ((client_sock = accept(server_sock, (struct sockaddr *)&client_addr, &alen)) < 0) {
                    fprintf(stderr, "accept failed\n");
                    exit(1);
                }
                if (client_count >= MAX_CLNT) {     /* 배열이 넘치지 않도록 */
                    close(client_sock);
                    continue;
                }
                client_socks[client_count++] = client_sock;
                event.events = EPOLLIN;
                event.data.fd = client_sock;
                epoll_ctl(epfd, EPOLL_CTL_ADD, client_sock, &event);
                printf("connected client: %d\n", client_sock);
            } else {
                handle_clnt(epfd, ep_events[i].data.fd);
            }
        }
    }
    close(server_sock);
    close(epfd);
    return 0;
}
 
void handle_clnt(int epoll_fd, int client_sock)
{
    int i, str_len;
    char msg[BUF_SIZE];
 
    if ((str_len = read(client_sock, msg, BUF_SIZE)) > 0)
        send_msg(msg, str_len);                     /* 연결된 모든 클라이언트에 전송 */
 
    epoll_ctl(epoll_fd, EPOLL_CTL_DEL, client_sock, NULL);
    close(client_sock);
    for (i = 0; i < client_count; i++) {
        if (client_sock == client_socks[i]) {
            for (; i < client_count - 1; i++)
                client_socks[i] = client_socks[i + 1];
            break;
        }
    }
    client_count--;
}
 
void send_msg(char *msg, int len)                   /* send to all */
{
    int i;
    for (i = 0; i < client_count; i++)
        write(client_socks[i], msg, len);
}
