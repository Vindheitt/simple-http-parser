#!/usr/bin/env bash
# gen_real_cl.sh — захват реальных HTTP-ответов с Content-Length.
# Печатает инфо, полное сообщение (cat -A) и rc парсера.
set -euo pipefail

DIR="${1:-../testFiles/real_cl}"
mkdir -p "$DIR"

urls=(
  "http://httpbin.org/robots.txt"
  "http://httpbin.org/bytes/16"
  "http://httpbin.org/status/404"
  "http://httpbin.org/json"
)

url_to_name() {
    local u="$1"
    u="${u#http://}"
    u="${u#https://}"
    printf '%s' "$u" | tr -c 'A-Za-z0-9._-' '_' | sed 's/__*/_/g; s/^_//; s/_$//'
}

for u in "${urls[@]}"; do
    echo
    echo "=============================================================="
    echo "URL:  $u"
    echo "=============================================================="

    name=$(url_to_name "$u")
    f="$DIR/${name}.txt"
    echo "Файл: $f"

    if ! curl -sS --http1.1 -i --max-time 10 --retry 1 "$u" -o "$f"; then
        echo "  FAIL: сеть/таймаут"
        rm -f "$f"; continue
    fi

    if grep -qiE '^Transfer-Encoding:.*chunked' "$f"; then
        echo "  SKIP: сервер вернул chunked ($(grep -i '^Transfer-Encoding:' "$f" | tr -d '\r'))"
        rm -f "$f"; continue
    fi
    if grep -qi '^Transfer-Encoding:' "$f"; then
        echo "  SKIP: есть Transfer-Encoding (не chunked, но всё равно не CL-only)"
        rm -f "$f"; continue
    fi
    if ! grep -qi '^Content-Length:' "$f"; then
        echo "  SKIP: нет Content-Length"
        rm -f "$f"; continue
    fi

    first=$(head -1 "$f" | tr -d '\r')
    case "$first" in
        HTTP/1.*) ;;
        *) echo "  SKIP: не HTTP/1.x: $first"; rm -f "$f"; continue ;;
    esac

    cl=$(grep -i '^Content-Length:' "$f" | head -1 | tr -d '\r' | awk -F: '{print $2}' | tr -d ' ')
    sz=$(wc -c < "$f")

    echo "  Статус:         $first"
    echo "  Content-Length: $cl"
    echo "  Размер файла:   $sz байт"
    echo

    echo "--- Полное HTTP-сообщение ($sz байт, ^M=CR, \$=конец строки, ^@=NUL) ---"
    if [ "$sz" -le 8192 ]; then
        cat -A "$f"
    else
        head -c 4096 "$f" | cat -A
        echo
        echo "... (обрезано до 4096 байт, всего $sz)"
    fi
    echo "--- Конец ---"
    echo

    echo "--- Парсер ---"
    set +e
    timeout 2 ../http-parser "$f" >/dev/null 2>&1
    rc=$?
    set -e
    if   [ "$rc" -eq 0 ];                        then echo "  rc=0 (Ok)"
    elif [ "$rc" -ge 129 ] && [ "$rc" -le 192 ]; then echo "  rc=$rc (SIGNAL $((rc-128)) — краш!)"
    elif [ "$rc" -eq 124 ];                      then echo "  rc=124 (timeout)"
    else                                              echo "  rc=$rc (Error)"
    fi
done

echo
echo "=============================================================="
echo "Готово. Файлы в $DIR/"
ls -la "$DIR/" 2>/dev/null || true
