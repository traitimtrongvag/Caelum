#!/usr/bin/env bash

set -euo pipefail

if [[ ! -f build/caelum.elf ]]; then
    printf 'Build the kernel first with: bash build.sh\n' >&2
    exit 2
fi

PROFILE="${1:-}"
if [[ -z "$PROFILE" && -f build/profile ]]; then
    PROFILE="$(<build/profile)"
elif [[ -z "$PROFILE" ]]; then
    PROFILE="generic"
fi

case "$PROFILE" in
    generic) QEMU_CPU="pentium" ;;
    i3-4005u) QEMU_CPU="Haswell" ;;
    *)
        printf 'Invalid profile: %s\n' "$PROFILE" >&2
        exit 2
        ;;
esac

if [[ -f build/profile && "$PROFILE" != "$(<build/profile)" ]]; then
    printf 'Built profile mismatch: built=%s requested=%s\n' \
        "$(<build/profile)" "$PROFILE" >&2
    exit 2
fi

exec qemu-system-i386 \
    -machine pc \
    -cpu "$QEMU_CPU" \
    -m 64M \
    -kernel build/caelum.elf \
    -display none \
    -monitor none \
    -serial stdio \
    -no-reboot \
    -no-shutdown \
    -S \
    -s
