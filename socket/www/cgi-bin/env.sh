#!/bin/sh
# env.sh - 쉘 스크립트 CGI: 서버가 넘겨준 CGI 환경변수를 출력
echo "Content-Type: text/plain; charset=UTF-8"
echo ""
echo "쉘 스크립트 CGI 실행 (PID $$)"
echo "REQUEST_METHOD=$REQUEST_METHOD"
echo "SCRIPT_NAME=$SCRIPT_NAME"
echo "QUERY_STRING=$QUERY_STRING"
echo "REMOTE_ADDR=$REMOTE_ADDR"
echo "GATEWAY_INTERFACE=$GATEWAY_INTERFACE"
if [ -n "$CONTENT_LENGTH" ]; then
    echo "CONTENT_LENGTH=$CONTENT_LENGTH"
    echo "CONTENT_TYPE=$CONTENT_TYPE"
    echo "--- body ---"
    head -c "$CONTENT_LENGTH"
    echo ""
fi
