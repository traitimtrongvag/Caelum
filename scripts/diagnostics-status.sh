#!/usr/bin/env bash

set -euo pipefail

if [[ $# -ne 2 || ! -f "$2" ]]; then
    printf 'HARNESS|ERROR|invalid_status_input\n' >&2
    exit 3
fi

status="$1"
log="$2"
case "$status" in
    33)
        if tr -d '\r' < "$log" | grep -Fqx 'CAELUM|RESULT|PASS'; then
            exit 0
        fi
        ;;
    35)
        if tr -d '\r' < "$log" | grep -Fqx 'CAELUM|RESULT|FAIL'; then
            exit 1
        fi
        ;;
    37)
        if tr -d '\r' < "$log" | grep -Fqx 'CAELUM|RESULT|BOOT_FAIL'; then
            exit 2
        fi
        ;;
    124|137)
        printf 'HARNESS|ERROR|timeout|30s\n' >&2
        exit 3
        ;;
esac

printf 'HARNESS|ERROR|unexpected_qemu_status|%s\n' "$status" >&2
exit 3
