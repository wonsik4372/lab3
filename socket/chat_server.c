/* chat_server.c */
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <errno.h>
#include <signal.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <sys/epoll.h>
 
#define QLEN        16
#define EPOLL_SIZE  128
#define BUF_SIZE    1024
#define NAME_LEN    32
#define MAX_CLNT    64
 
typedef struct {
    int  fd;
    char name[NAME_LEN];            /* 빈 문자열이면 아직 대화명 미등록 */
    char buf[BUF_SIZE];             /* 아직 '\n' 이 오지 않은 부분 */
    int  len;
} client_t;
 
client_t clients[MAX_CLNT];
int client_count = 0;
int epfd;
 
static client_t *find_client(int fd)
{
    for (int i = 0; i < client_count; i++)
        if (clients[i].fd == fd) return &clients[i];
    return NULL;
}
 
/* except 를 제외한 모든 (대화명이 등록된) 클라이언트에게 전송 */
static void send_msg(const char *msg, int except)
{
    int len = strlen(msg);
    for (int i = 0; i < client_count; i++)
        if (clients[i].fd != except && clients[i].name[0])
            write(clients[i].fd, msg, len);
}
 
static void remove_client(int fd)
{
    char msg[BUF_SIZE];
    client_t *c = find_client(fd);
    if (!c) return;
    if (c->name[0]) {
        snprintf(msg, sizeof(msg), "*** %s 님이 나갔습니다 (%d명 접속 중)\n", c->name, client_count - 1);
        printf("%s", msg);
        send_msg(msg, fd);
    }
    epoll_ctl(epfd, EPOLL_CTL_DEL, fd, NULL);
    close(fd);
    *c = clients[--client_count];       /* 마지막 원소를 빈 자리로 옮김 */
}
 
/* 완성된 한 줄 처리. 반환값 -1 이면 연결 종료 */
static int handle_line(client_t *c, char *line)
{
    char msg[BUF_SIZE + NAME_LEN + 8];
 
    if (!c->name[0]) {                  /* 첫 줄 = 대화명 등록 */
        if (!line[0]) return 0;
        snprintf(c->name, NAME_LEN, "%s", line);
        snprintf(msg, sizeof(msg), "*** %s 님이 들어왔습니다 (%d명 접속 중)\n", c->name, client_count);
        printf("%s", msg);
        send_msg(msg, -1);
        return 0;
    }
    if (strcmp(line, "/quit") == 0)
        return -1;
    if (strcmp(line, "/who") == 0) {    /* 요청한 클라이언트에게만 응답 */
        int n = snprintf(msg, sizeof(msg), "*** 접속자:");
        for (int i = 0; i < client_count && n < (int)sizeof(msg) - NAME_LEN - 2; i++)
            if (clients[i].name[0])
                n += snprintf(msg + n, sizeof(msg) - n, " %s", clients[i].name);
        snprintf(msg + n, sizeof(msg) - n, "\n");
        write(c->fd, msg, strlen(msg));
        return 0;
    }
    snprintf(msg, sizeof(msg), "[%s] %s\n", c->name, line);
    printf("%s", msg);                  /* 서버 로그 */
    send_msg(msg, c->fd);               /* 보낸 사람을 제외하고 전송 */
    return 0;
}
 
static void handle_clnt(int fd)
{
    client_t *c = find_client(fd);
    int n = read(fd, c->buf + c->len, BUF_SIZE - 1 - c->len);
    if (n <= 0) {                       /* 0 = 상대가 연결 종료, -1 = 오류 */
        remove_client(fd);
        return;
    }
    c->len += n;
    c->buf[c->len] = '\0';
 
    char *start = c->buf, *nl;
    while ((nl = strchr(start, '\n')) != NULL) {     /* 완성된 줄만 꺼냄 */
        *nl = '\0';
        if (nl > start && nl[-1] == '\r') nl[-1] = '\0';
        if (handle_line(c, start) < 0) {
            remove_client(fd);
            return;
        }
        start = nl + 1;
    }
    c->len = strlen(start);             /* 남은 반쪽 줄을 버퍼 앞으로 */
    memmove(c->buf, start, c->len + 1);
    if (c->len == BUF_SIZE - 1)         /* 줄이 너무 길면 버림 */
        c->len = 0;
}
 
int main(int argc, char *argv[])
{
    int server_sock, client_sock, option = 1;
    struct sockaddr_in server_addr, client_addr;
    socklen_t alen;
    struct epoll_event event, ep_events[EPOLL_SIZE];
    int port = argc > 1 ? atoi(argv[1]) : 4000;
 
    signal(SIGPIPE, SIG_IGN);           /* 끊긴 소켓에 write 해도 서버가 죽지 않도록 */
    if ((server_sock = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
        perror("socket() failed");
        exit(1);
    }
    setsockopt(server_sock, SOL_SOCKET, SO_REUSEADDR, &option, sizeof(option));
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(port);
    server_addr.sin_addr.s_addr = htonl(INADDR_ANY);
    if (bind(server_sock, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("bind() failed");
        exit(1);
    }
    if (listen(server_sock, QLEN) < 0) {
        perror("listen");
        exit(1);
    }
    epfd = epoll_create(EPOLL_SIZE);
    event.events = EPOLLIN;
    event.data.fd = server_sock;
    epoll_ctl(epfd, EPOLL_CTL_ADD, server_sock, &event);
 
    setvbuf(stdout, NULL, _IOLBF, 0);
    printf("chat server listening on port %d\n", port);
    while (1) {
        int event_cnt = epoll_wait(epfd, ep_events, EPOLL_SIZE, -1);
        if (event_cnt == -1) {
            if (errno == EINTR) continue;
            perror("epoll_wait");
            break;
        }
        for (int i = 0; i < event_cnt; i++) {
            int fd = ep_events[i].data.fd;
            if (fd == server_sock) {
                alen = sizeof(client_addr);
                if ((client_sock = accept(server_sock, (struct sockaddr *)&client_addr, &alen)) < 0)
                    continue;
                if (client_count >= MAX_CLNT) {
                    write(client_sock, "*** 서버가 가득 찼습니다\n", strlen("*** 서버가 가득 찼습니다\n"));
                    close(client_sock);
                    continue;
                }
                memset(&clients[client_count], 0, sizeof(client_t));
                clients[client_count++].fd = client_sock;
                event.events = EPOLLIN;
                event.data.fd = client_sock;
                epoll_ctl(epfd, EPOLL_CTL_ADD, client_sock, &event);
                printf("connected client: fd %d (%s:%d)\n", client_sock,
                       inet_ntoa(client_addr.sin_addr), ntohs(client_addr.sin_port));
            } else {
                handle_clnt(fd);
            }
        }
    }
    close(server_sock);
    close(epfd);
    return 0;
}
