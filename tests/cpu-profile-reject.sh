#!/usr/bin/env bash

set -euo pipefail

ROOT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT_DIR"

if [[ ! -f build/caelum.elf || ! -f build/profile ]]; then
    printf 'CPU_PROFILE|ERROR|kernel_not_built\n' >&2
    exit 1
fi
if [[ "$(<build/profile)" != "i3-4005u" ]]; then
    printf 'CPU_PROFILE|ERROR|requires_i3-4005u_build\n' >&2
    exit 1
fi

assert_rejected_cpu() {
    local model="$1"
    local label="$2"
    local log="build/cpu-profile-reject-${label}.log"
    local host_status

    set +e
    python3 ./scripts/run_qemu.py i3-4005u \
        --cpu-model "$model" \
        --log-path "$log"
    host_status=$?
    set -e

    if [[ "$host_status" -ne 2 ]] \
        || ! tr -d '\r' < "$log" | grep -Fqx 'CAELUM|INIT|FAIL|cpu|1' \
        || tr -d '\r' < "$log" | grep -Fq 'CAELUM|TEST|'; then
        printf 'CPU_PROFILE|FAIL|unsupported_cpu_not_rejected|%s|status=%s\n' \
            "$model" "$host_status" >&2
        exit 1
    fi
}

assert_rejected_cpu pentium pentium
assert_rejected_cpu Haswell,-cmov no-cmov

printf 'CPU_PROFILE|PASS|unsupported_cpu_rejected\n'
