#!/usr/bin/env bash
# run_all_tests.sh — прогоняет ../http-parser на всех testFiles/genTests/*.txt,
# сравнивает с ожидаемым статусом, показывает только проблемные кейсы.
# 0 = ожидается Ok (rc=0), 1 = ожидается Error (rc != 0)
set -u
shopt -s nullglob

DIR="${1:-../testFiles/genTests}"
BIN="${2:-../http-parser}"

[ -x "$BIN" ] || { printf 'Нет бинарника: %s (собери make)\n' "$BIN"; exit 2; }

declare -A expect=(
  # --- положительные: Ok
  [req_get.txt]=0
  [req_head.txt]=0
  [req_post_body.txt]=0
  [resp_200.txt]=0
  [resp_404_reason_spaces.txt]=0
  [resp_http10.txt]=0
  [resp_version_110.txt]=0
  [resp_version_1_255.txt]=0
  [reg_user_agent_spaces.txt]=0
  [reg_content_length_lowercase.txt]=0
  [bnd_binary_body.txt]=0
  [bnd_content_length_zero.txt]=0
  [bnd_duplicate_headers.txt]=0
  [bnd_headers_only.txt]=0

  # --- отрицательные: Error
  [neg_empty.txt]=1
  [neg_lf_only.txt]=1
  [neg_bad_request_line.txt]=1
  [neg_header_no_colon.txt]=1
  [neg_bad_status_code.txt]=1
  [neg_status_too_small.txt]=1
  [neg_status_too_big.txt]=1
  [neg_status_non_numeric.txt]=1
  [neg_status_trailing.txt]=1
  [neg_version_no_slash.txt]=1
  [neg_version_no_dot.txt]=1
  [neg_version_overflow_minor.txt]=1
  [neg_version_overflow_major.txt]=1
  [neg_version_zero_major.txt]=1
  [reg_truncated_body.txt]=1
  [reg_chunked.txt]=1
  [reg_options.txt]=1
)

pass=0; fail=0; crash=0; nomap=0; issues=()

for f in "$DIR"/*.txt; do
  name=$(basename "$f")
  want="${expect[$name]:-}"

  out=$(timeout 2 "$BIN" "$f" 2>&1)
  rc=$?

  if [ -z "$want" ]; then
    printf 'NOMAP   %-38s rc=%d (нет ожидания — добавь в таблицу)\n' "$name" "$rc"
    ((nomap++)) || true
    continue
  fi

  if [ "$rc" -eq 124 ]; then
    printf 'TIMEOUT %-38s (нет ответа за 2с)\n' "$name"
    issues+=("TIMEOUT $name")
    ((fail++)) || true; continue
  fi

  # только настоящие сигналы (bash: 128+signal); 255 — это -1, не сигнал
  if [ "$rc" -ge 129 ] && [ "$rc" -le 192 ]; then
    sig=$((rc - 128))
    printf 'CRASH   %-38s signal %d (rc=%d)\n' "$name" "$sig" "$rc"
    issues+=("CRASH   $name → signal $sig")
    ((crash++)) || true; continue
  fi

  actual=0; [ "$rc" -ne 0 ] && actual=1

  if [ "$actual" -eq "$want" ]; then
    printf 'ok      %-38s rc=%d\n' "$name" "$rc"
    ((pass++)) || true
  else
    if [ "$want" -eq 0 ]; then
      printf 'FAIL    %-38s ожидался Ok,   rc=%d\n' "$name" "$rc"
    else
      printf 'MISS    %-38s ожидался Error, rc=%d ← молча принят\n' "$name" "$rc"
    fi
    preview=$(printf '%s' "$out" | head -3 | tr '\n' '|')
    issues+=("$name → rc=$rc | $preview")
    ((fail++)) || true
  fi
done

echo
printf 'Итого: ok=%d fail=%d crash=%d nomap=%d\n' "$pass" "$fail" "$crash" "$nomap"

if [ ${#issues[@]} -gt 0 ]; then
  echo
  echo 'Проблемные кейсы:'
  for i in "${issues[@]}"; do
    printf '  %s\n' "$i"
  done
fi

[ $((fail + crash)) -eq 0 ]
