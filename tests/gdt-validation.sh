#!/usr/bin/env bash

set -euo pipefail

ROOT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
tmp_dir="$(mktemp -d)"
trap 'rm -rf "$tmp_dir"' EXIT

gcc -m32 -std=c11 -Wall -Wextra -Werror \
    "$ROOT_DIR/tests/gdt-validation.c" \
    -o "$tmp_dir/gdt-validation"
"$tmp_dir/gdt-validation"
