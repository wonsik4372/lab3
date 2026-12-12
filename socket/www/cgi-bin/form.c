/* form.c - C 로 작성한 CGI 프로그램 (form.cgi 로 컴파일)
 * GET 이면 QUERY_STRING, POST 이면 표준 입력에서 CONTENT_LENGTH 만큼 읽은
 * application/x-www-form-urlencoded 데이터("이름=값&이름=값", '+'=공백, %XX=바이트)를
 * 디코딩하여 HTML 표로 출력함. CGI 규약: 헤더 -> 빈 줄 -> 본문을 stdout 으로 출력 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
 
static void url_decode(char *s)
{
    char *o = s;
    for (; *s; s++, o++) {
        if (*s == '+') *o = ' ';
        else if (*s == '%' && isxdigit((unsigned char)s[1]) && isxdigit((unsigned char)s[2])) {
            char hex[3] = { s[1], s[2], 0 };
            *o = (char)strtol(hex, NULL, 16);
            s += 2;
        } else *o = *s;
    }
    *o = '\0';
}
 
static void html_escape(const char *s)
{
    for (; *s; s++) {
        switch (*s) {
        case '<': fputs("&lt;", stdout); break;
        case '>': fputs("&gt;", stdout); break;
        case '&': fputs("&amp;", stdout); break;
        case '"': fputs("&quot;", stdout); break;
        default:  putchar(*s);
        }
    }
}
 
int main(void)
{
    const char *method = getenv("REQUEST_METHOD");
    char *data = NULL;
 
    if (method && !strcmp(method, "POST")) {
        long len = getenv("CONTENT_LENGTH") ? atol(getenv("CONTENT_LENGTH")) : 0;
        if (len < 0 || len > 65536) len = 0;
        data = calloc(len + 1, 1);
        if (len > 0 && fread(data, 1, len, stdin) != (size_t)len) data[0] = '\0';
    } else {
        const char *q = getenv("QUERY_STRING");
        data = strdup(q ? q : "");
    }
 
    printf("Content-Type: text/html; charset=UTF-8\r\n\r\n");     /* CGI 헤더 + 빈 줄 */
    printf("<!DOCTYPE html><html><head><meta charset=\"UTF-8\"><title>form.cgi</title></head><body>\n");
    printf("<h1>form.cgi 결과</h1>\n<p>REQUEST_METHOD = %s</p>\n", method ? method : "(none)");
    printf("<table border=\"1\"><tr><th>이름</th><th>값</th></tr>\n");
    for (char *save, *pair = strtok_r(data, "&", &save); pair; pair = strtok_r(NULL, "&", &save)) {
        char *eq = strchr(pair, '=');
        char *val = eq ? (*eq = '\0', eq + 1) : "";
        url_decode(pair);
        url_decode(val);
        printf("<tr><td>"); html_escape(pair);
        printf("</td><td>"); html_escape(val);
        printf("</td></tr>\n");
    }
    printf("</table>\n<p><a href=\"/\">처음으로</a></p></body></html>\n");
    free(data);
    return 0;
}
