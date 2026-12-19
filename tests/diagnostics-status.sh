#!/usr/bin/env bash

set -euo pipefail

ROOT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
tmp_dir="$(mktemp -d)"
trap 'rm -rf "$tmp_dir"' EXIT

assert_status() {
    local qemu_status="$1"
    local result="$2"
    local expected="$3"
    local actual
    if [[ "${4:-lf}" == crlf ]]; then
        printf 'CAELUM|RESULT|%s\r\n' "$result" > "$tmp_dir/serial.log"
    else
        printf 'CAELUM|RESULT|%s\n' "$result" > "$tmp_dir/serial.log"
    fi

    set +e
    bash "$ROOT_DIR/scripts/diagnostics-status.sh" "$qemu_status" "$tmp_dir/serial.log" 2>/dev/null
    actual=$?
    set -e

    if [[ "$actual" -ne "$expected" ]]; then
        printf 'status mapping failed: qemu=%s result=%s expected=%s actual=%s\n' \
            "$qemu_status" "$result" "$expected" "$actual" >&2
        exit 1
    fi
}

assert_status 33 PASS 0
assert_status 33 PASS 0 crlf
assert_status 35 FAIL 1
assert_status 35 FAIL 1 crlf
assert_status 37 BOOT_FAIL 2
assert_status 37 BOOT_FAIL 2 crlf
assert_status 33 FAIL 3
assert_status 124 FAIL 3
printf 'RUNNER|PASS|status_mapping\n'
