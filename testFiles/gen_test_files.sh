#!/usr/bin/env bash
# gen_test_files.sh — создаёт HTTP-фикстуры в testFiles/
# Запуск: bash gen_test_files.sh [DIR]
set -euo pipefail

DIR="${1:-../testFiles/genTests}"
mkdir -p "$DIR"

# ---------------- Позитив (ожидается Ok) ----------------
printf 'GET /index.html HTTP/1.1\r\nHost: example.com\r\nUser-Agent: test/1.0\r\n\r\n' \
  > "$DIR/req_get.txt"

printf 'HEAD / HTTP/1.1\r\nHost: x\r\n\r\n' \
  > "$DIR/req_head.txt"

printf 'POST /api HTTP/1.1\r\nHost: x\r\nContent-Length: 5\r\n\r\nhello' \
  > "$DIR/req_post_body.txt"

printf 'HTTP/1.1 200 OK\r\nContent-Type: text/plain\r\nContent-Length: 2\r\n\r\nhi' \
  > "$DIR/resp_200.txt"

printf 'HTTP/1.1 404 Not Found\r\nContent-Length: 0\r\n\r\n' \
  > "$DIR/resp_404_reason_spaces.txt"

printf 'HTTP/1.0 200 OK\r\nContent-Length: 0\r\n\r\n' \
  > "$DIR/resp_http10.txt"

# Твоя фича: многоцифровый minor. 1.10 = {1,10}, не {1,1}.
printf 'GET / HTTP/1.10\r\n\r\n' \
  > "$DIR/resp_version_110.txt"

# Граница uint8: minor=255 — валидно.
printf 'GET / HTTP/1.255\r\n\r\n' \
  > "$DIR/resp_version_1_255.txt"

# Регрессия: значение заголовка не режется по пробелам.
printf 'GET / HTTP/1.1\r\nUser-Agent: Mozilla/5.0 (X11; Linux)\r\n\r\n' \
  > "$DIR/reg_user_agent_spaces.txt"

# Регрессия: Content-Length регистронезависим (тело должно быть 5 байт).
printf 'POST /x HTTP/1.1\r\ncontent-length: 5\r\n\r\nhello' \
  > "$DIR/reg_content_length_lowercase.txt"

# Бинарное тело 5 байт: 'A' 0x00 'B' 0xFF 'C'. Ноль-байт внутри.
printf 'POST /b HTTP/1.1\r\nContent-Length: 5\r\n\r\nA\000B\377C' \
  > "$DIR/bnd_binary_body.txt"

printf 'POST /x HTTP/1.1\r\nContent-Length: 0\r\n\r\n' \
  > "$DIR/bnd_content_length_zero.txt"

printf 'HTTP/1.1 200 OK\r\nSet-Cookie: a=1\r\nSet-Cookie: b=2\r\n\r\n' \
  > "$DIR/bnd_duplicate_headers.txt"

printf 'GET / HTTP/1.1\r\nHost: x\r\n\r\n' \
  > "$DIR/bnd_headers_only.txt"

# ---------------- Негатив (ожидается Error) ----------------
: > "$DIR/neg_empty.txt"

# Только \n (без \r). По строгой спеке — Error. Помяни как решение.
printf 'GET / HTTP/1.1\nHost: x\n\n' \
  > "$DIR/neg_lf_only.txt"

printf 'GET\r\n\r\n' \
  > "$DIR/neg_bad_request_line.txt"

printf 'GET / HTTP/1.1\r\nHost example.com\r\n\r\n' \
  > "$DIR/neg_header_no_colon.txt"

# 2-значный код: сейчас должен давать Error (range check 100..599).
# Если у тебя этот файл падает — дело в другом (см. пункт 2 выше).
printf 'HTTP/1.1 20 OK\r\n\r\n' \
  > "$DIR/neg_bad_status_code.txt"

printf 'HTTP/1.1 99 OK\r\n\r\n' \
  > "$DIR/neg_status_too_small.txt"

printf 'HTTP/1.1 600 OK\r\n\r\n' \
  > "$DIR/neg_status_too_big.txt"

# Триггерит nullptr-путь в createMessage (stoi invalid_argument).
# Ожидается Error, не краш.
printf 'HTTP/1.1 abc OK\r\n\r\n' \
  > "$DIR/neg_status_non_numeric.txt"

# Триггерит nullptr-путь (pos != size, хвост после числа).
printf 'HTTP/1.1 200a OK\r\n\r\n' \
  > "$DIR/neg_status_trailing.txt"

printf 'GET / HTTP1.1\r\n\r\n' \
  > "$DIR/neg_version_no_slash.txt"

printf 'GET / HTTP/11\r\n\r\n' \
  > "$DIR/neg_version_no_dot.txt"

# uint8 overflow: 256 не влезает, должно быть Error, а не {1,0}.
printf 'GET / HTTP/1.256\r\n\r\n' \
  > "$DIR/neg_version_overflow_minor.txt"

printf 'GET / HTTP/256.1\r\n\r\n' \
  > "$DIR/neg_version_overflow_major.txt"

printf 'GET / HTTP/0.1\r\n\r\n' \
  > "$DIR/neg_version_zero_major.txt"

# Content-Length: 10, фактически 3 байта. Сейчас parseBody не проверяет gcount.
printf 'POST /x HTTP/1.1\r\nContent-Length: 10\r\n\r\nabc' \
  > "$DIR/reg_truncated_body.txt"

# Transfer-Encoding: chunked не поддержан — должно быть Error, не «молча Ok».
printf 'POST /x HTTP/1.1\r\nTransfer-Encoding: chunked\r\n\r\n5\r\nhello\r\n0\r\n\r\n' \
  > "$DIR/reg_chunked.txt"

# OPTIONS нет в enum — сейчас уйдёт в response-ветку и упадёт на parseVersion.
# После добавления в enum станет Ok — тест-страховка.
printf 'OPTIONS * HTTP/1.1\r\nHost: x\r\n\r\n' \
  > "$DIR/reg_options.txt"

# ---------------- Самопроверка ----------------
echo "Создано: $(find "$DIR" -maxdepth 1 -name '*.txt' | wc -l) файлов в $DIR"
echo
echo "Проверка размеров тел (должно быть ровно столько, сколько в Content-Length):"
for n in bnd_binary_body req_post_body reg_content_length_lowercase reg_truncated_body; do
  f="$DIR/$n.txt"
  [ -f "$f" ] || continue
  printf '  %-30s %s байт\n' "$n.txt" "$(wc -c < "$f")"
done
