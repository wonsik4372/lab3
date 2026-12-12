/* webserver.c */
#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <string.h>
#include <strings.h>
#include <fcntl.h>
#include <unistd.h>
#include <signal.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <sys/socket.h>
#include <sys/select.h>
#include <arpa/inet.h>
 
#define QLEN      10                /* request queue size */
#define BUF_SIZE  8192
#define MAX_BODY  (1 << 20)         /* POST 본문 최대 1MB */
 
static const char *docroot = "www";
static char client_ip[INET_ADDRSTRLEN];
 
/* ---------- 응답 전송 ---------- */
static void write_all(int fd, const void *buf, size_t len)
{
    const char *p = buf;
    while (len > 0) {
        ssize_t n = write(fd, p, len);
        if (n <= 0) { if (errno == EINTR) continue; return; }
        p += n; len -= n;
    }
}
 
static void send_header(int sock, int code, const char *reason, const char *type, long len)
{
    char hdr[512];
    int n = snprintf(hdr, sizeof(hdr),
                     "HTTP/1.1 %d %s\r\n"
                     "Server: lab3-webserver/1.0\r\n"
                     "Content-Type: %s\r\n", code, reason, type);
    if (len >= 0)
        n += snprintf(hdr + n, sizeof(hdr) - n, "Content-Length: %ld\r\n", len);
    n += snprintf(hdr + n, sizeof(hdr) - n, "Connection: close\r\n\r\n");   /* 빈 줄 = 헤더 끝 */
    write_all(sock, hdr, n);
}
 
/* 강의 예제 send_err() 를 상태 코드별로 일반화 */
static void send_err(int sock, int code, const char *reason)
{
    char html[256];
    int n = snprintf(html, sizeof(html),
                     "<html><head><title>%d %s</title></head>"
                     "<body><h1>%d %s</h1></body></html>\r\n", code, reason, code, reason);
    printf("  -> %d %s\n", code, reason);
    send_header(sock, code, reason, "text/html; charset=UTF-8", n);
    write_all(sock, html, n);
}
 
static const char *mime_type(const char *path)
{
    const char *ext = strrchr(path, '.');
    if (!ext) return "application/octet-stream";
    if (!strcasecmp(ext, ".html") || !strcasecmp(ext, ".htm")) return "text/html; charset=UTF-8";
    if (!strcasecmp(ext, ".txt"))  return "text/plain; charset=UTF-8";
    if (!strcasecmp(ext, ".css"))  return "text/css";
    if (!strcasecmp(ext, ".js"))   return "application/javascript";
    if (!strcasecmp(ext, ".png"))  return "image/png";
    if (!strcasecmp(ext, ".jpg") || !strcasecmp(ext, ".jpeg")) return "image/jpeg";
    if (!strcasecmp(ext, ".gif"))  return "image/gif";
    return "application/octet-stream";
}
 
/* ---------- GET: 정적 파일 ---------- */
static void send_file(int sock, const char *urlpath)
{
    char path[1024];
    struct stat st;
 
    snprintf(path, sizeof(path), "%s%s", docroot, urlpath);
    if (stat(path, &st) == 0 && S_ISDIR(st.st_mode)) {          /* 디렉토리 -> index.html */
        strncat(path, path[strlen(path) - 1] == '/' ? "index.html" : "/index.html",
                sizeof(path) - strlen(path) - 1);
    }
    int fd = open(path, O_RDONLY);
    if (fd < 0 || fstat(fd, &st) < 0 || !S_ISREG(st.st_mode)) {
        if (fd >= 0) close(fd);
        send_err(sock, 404, "Not Found");
        return;
    }
    printf("  -> 200 OK  %s (%ld bytes)\n", path, (long)st.st_size);
    send_header(sock, 200, "OK", mime_type(path), st.st_size);
    char buf[BUF_SIZE];
    ssize_t n;
    while ((n = read(fd, buf, sizeof(buf))) > 0)
        write_all(sock, buf, n);
    close(fd);
}
 
/* ---------- CGI 실행 ---------- */
static void run_cgi(int sock, const char *method, const char *urlpath, const char *query,
                    const char *ctype, const char *body, long body_len)
{
    char script[1024];
    int in_pipe[2], out_pipe[2];        /* in: 서버 -> CGI stdin, out: CGI stdout -> 서버 */
    struct stat st;
 
    snprintf(script, sizeof(script), "%s%s", docroot, urlpath);
    if (stat(script, &st) < 0 || !S_ISREG(st.st_mode)) { send_err(sock, 404, "Not Found"); return; }
    if (access(script, X_OK) < 0)                      { send_err(sock, 403, "Forbidden"); return; }
    if (pipe(in_pipe) < 0 || pipe(out_pipe) < 0)       { send_err(sock, 500, "Internal Server Error"); return; }
 
    pid_t pid = fork();
    if (pid < 0) { send_err(sock, 500, "Internal Server Error"); return; }
    if (pid == 0) {                                     /* 자식: CGI 프로그램 */
        char len[32];
        dup2(in_pipe[0], STDIN_FILENO);
        dup2(out_pipe[1], STDOUT_FILENO);
        close(in_pipe[0]); close(in_pipe[1]); close(out_pipe[0]); close(out_pipe[1]);
        close(sock);
        snprintf(len, sizeof(len), "%ld", body_len);
        setenv("GATEWAY_INTERFACE", "CGI/1.1", 1);      /* CGI 표준 환경변수 */
        setenv("SERVER_PROTOCOL", "HTTP/1.1", 1);
        setenv("SERVER_SOFTWARE", "lab3-webserver/1.0", 1);
        setenv("REQUEST_METHOD", method, 1);
        setenv("SCRIPT_NAME", urlpath, 1);
        setenv("QUERY_STRING", query ? query : "", 1);
        setenv("REMOTE_ADDR", client_ip, 1);
        if (body_len > 0) {
            setenv("CONTENT_LENGTH", len, 1);
            setenv("CONTENT_TYPE", ctype ? ctype : "", 1);
        }
        execl(script, script, (char *)NULL);
        printf("Status: 500\r\nContent-Type: text/plain\r\n\r\nexec failed: %s\n", strerror(errno));
        exit(1);
    }
    /* 부모: 본문 전달 후 출력 수집 */
    close(in_pipe[0]);
    close(out_pipe[1]);
    if (body_len > 0)
        write_all(in_pipe[1], body, body_len);
    close(in_pipe[1]);                                  /* CGI 에게 EOF */
 
    size_t cap = BUF_SIZE, len = 0;
    char *out = malloc(cap);
    ssize_t n;
    while ((n = read(out_pipe[0], out + len, cap - len)) > 0) {
        len += n;
        if (len == cap) out = realloc(out, cap *= 2);
    }
    close(out_pipe[0]);
    int status;
    waitpid(pid, &status, 0);
 
    /* CGI 출력 = 헤더들 + 빈 줄 + 본문. 서버는 상태줄만 붙여서 전달 */
    char *sep = NULL;
    for (size_t i = 0; i + 1 < len; i++) {
        if (out[i] == '\n' && out[i + 1] == '\n') { sep = out + i; break; }
        if (i + 3 < len && !memcmp(out + i, "\r\n\r\n", 4)) { sep = out + i; break; }
    }
    if (!sep || !WIFEXITED(status) || WEXITSTATUS(status) != 0) {
        send_err(sock, 500, "Internal Server Error");
        free(out);
        return;
    }
    char statusline[64] = "HTTP/1.1 200 OK\r\n";
    if (!strncasecmp(out, "Status:", 7)) {              /* CGI 가 상태를 직접 지정한 경우 */
        int code = atoi(out + 7);
        snprintf(statusline, sizeof(statusline), "HTTP/1.1 %d CGI\r\n", code);
    }
    printf("  -> CGI %s (exit %d, %zu bytes)\n", script, WEXITSTATUS(status), len);
    write_all(sock, statusline, strlen(statusline));
    write_all(sock, "Connection: close\r\n", 19);
    write_all(sock, out, len);
    free(out);
}
 
/* ---------- 요청 처리 (강의 예제의 handle_clnt) ---------- */
static void handle_clnt(int client_sock)
{
    char *req = malloc(BUF_SIZE + MAX_BODY + 1);
    long recvd = 0, hdr_len = -1, content_len = 0;
    ssize_t n;
 
    /* 1) 헤더 끝(빈 줄)이 나올 때까지 읽기 */
    while (hdr_len < 0 && recvd < BUF_SIZE) {
        if ((n = read(client_sock, req + recvd, BUF_SIZE - recvd)) <= 0) { free(req); return; }
        recvd += n;
        req[recvd] = '\0';
        char *e = strstr(req, "\r\n\r\n");
        if (e) hdr_len = e - req + 4;
    }
    if (hdr_len < 0) { send_err(client_sock, 400, "Bad Request"); free(req); return; }
 
    /* 2) 요청 라인: <메소드> <주소> <프로토콜> */
    char method[16], target[2048], proto[16];
    if (sscanf(req, "%15s %2047s %15s", method, target, proto) != 3 || strncmp(proto, "HTTP/", 5)) {
        send_err(client_sock, 400, "Bad Request"); free(req); return;
    }
    printf("%s %s %s  (from %s)\n", method, target, proto, client_ip);
 
    /* 3) 필요한 헤더 */
    char ctype[256] = "";
    for (char *line = strstr(req, "\r\n") + 2; line < req + hdr_len - 2; ) {
        char *eol = strstr(line, "\r\n");
        if (!strncasecmp(line, "Content-Length:", 15)) content_len = atol(line + 15);
        else if (!strncasecmp(line, "Content-Type:", 13)) {
            char *v = line + 13; while (*v == ' ') v++;
            snprintf(ctype, sizeof(ctype), "%.*s", (int)(eol - v), v);
        }
        line = eol + 2;
    }
    if (content_len < 0 || content_len > MAX_BODY) {
        send_err(client_sock, 413, "Payload Too Large"); free(req); return;
    }
    /* 4) 본문을 Content-Length 만큼 마저 읽기 */
    while (recvd - hdr_len < content_len) {
        if ((n = read(client_sock, req + recvd, hdr_len + content_len - recvd)) <= 0) break;
        recvd += n;
    }
    char *body = req + hdr_len;
    long body_len = recvd - hdr_len < content_len ? recvd - hdr_len : content_len;
 
    /* 5) 경로와 쿼리 분리, 경로 검사 */
    char *query = strchr(target, '?');
    if (query) *query++ = '\0';
    if (target[0] != '/' || strstr(target, "..")) {
        send_err(client_sock, 403, "Forbidden"); free(req); return;
    }
    int is_cgi = !strncmp(target, "/cgi-bin/", 9);
 
    if (!strcmp(method, "GET")) {
        if (is_cgi) run_cgi(client_sock, method, target, query, NULL, NULL, 0);
        else        send_file(client_sock, target);
    } else if (!strcmp(method, "POST")) {
        if (is_cgi) run_cgi(client_sock, method, target, query, ctype, body, body_len);
        else        send_err(client_sock, 405, "Method Not Allowed");
    } else {
        send_err(client_sock, 501, "Not Implemented");
    }
    free(req);
}
 
int main(int argc, char *argv[])
{
    int sockfd, new_fd, opt = 1;
    struct sockaddr_in server_addr, client_addr;
    socklen_t alen;
    fd_set readfds, activefds;
    int i, maxfd, port = argc > 1 ? atoi(argv[1]) : 8080;
 
    if (argc > 2) docroot = argv[2];
    signal(SIGPIPE, SIG_IGN);
    if ((sockfd = socket(AF_INET, SOCK_STREAM, 0)) < 0) { perror("socket() failed"); exit(1); }
    setsockopt(sockfd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(port);
    server_addr.sin_addr.s_addr = htonl(INADDR_ANY);
    if (bind(sockfd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) { perror("bind() failed"); exit(1); }
    if (listen(sockfd, QLEN) < 0) { fprintf(stderr, "listen failed\n"); exit(1); }
 
    FD_ZERO(&activefds);
    FD_SET(sockfd, &activefds);
    maxfd = sockfd;
    setvbuf(stdout, NULL, _IOLBF, 0);
    printf("Server up and running. http://127.0.0.1:%d/  (docroot: %s)\n", port, docroot);
    while (1) {
        readfds = activefds;
        if (select(maxfd + 1, &readfds, NULL, NULL, NULL) < 0) {
            if (errno == EINTR) continue;
            perror("select"); exit(EXIT_FAILURE);
        }
        for (i = 0; i <= maxfd; i++) {
            if (!FD_ISSET(i, &readfds)) continue;
            if (i == sockfd) {
                alen = sizeof(client_addr);
                if ((new_fd = accept(sockfd, (struct sockaddr *)&client_addr, &alen)) < 0) continue;
                FD_SET(new_fd, &activefds);
                if (new_fd > maxfd) maxfd = new_fd;
            } else {
                alen = sizeof(client_addr);
                getpeername(i, (struct sockaddr *)&client_addr, &alen);
                inet_ntop(AF_INET, &client_addr.sin_addr, client_ip, sizeof(client_ip));
                handle_clnt(i);
                close(i);                   /* HTTP/1.0 처럼 요청 하나 처리 후 연결 종료 */
                FD_CLR(i, &activefds);
            }
        }
    }
    close(sockfd);
}
