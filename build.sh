#!/usr/bin/env bash

set -euo pipefail

ROOT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
cd "$ROOT_DIR"

PROFILE="${1:-generic}"
case "$PROFILE" in
    generic)
        RUST_TARGET="i586-unknown-linux-gnu"
        RUST_CPU="i586"
        RUST_FEATURES="-sse,-sse2,-fxsr,-avx,-avx2"
        C_ARCH="-march=i586"
        REQUIRE_I3_FEATURES=0
        ;;
    i3-4005u)
        RUST_TARGET="i686-unknown-linux-gnu"
        RUST_CPU="i686"
        RUST_FEATURES="+sse,+sse2,+sse3,+ssse3,+sse4.1,+sse4.2,-avx,-avx2,-fma,-f16c,-xsave,-xsaveopt"
        C_ARCH="-march=i586"
        REQUIRE_I3_FEATURES=1
        ;;
    *)
        printf 'BUILD|ERROR|invalid_profile|%s\n' "$PROFILE" >&2
        printf 'Usage: bash build.sh [generic|i3-4005u]\n' >&2
        exit 2
        ;;
esac

for tool in cargo rustup gcc g++ ld nasm; do
    if ! command -v "$tool" >/dev/null 2>&1; then
        printf 'BUILD|ERROR|missing_tool|%s\n' "$tool" >&2
        exit 2
    fi
done

if ! rustup target list --installed --toolchain nightly | grep -qx "$RUST_TARGET"; then
    printf 'BUILD|ERROR|missing_rust_target|%s\n' "$RUST_TARGET" >&2
    printf 'Install it with: rustup target add --toolchain nightly %s\n' "$RUST_TARGET" >&2
    exit 2
fi

mkdir -p build

(
    cd rust_module
    RUSTFLAGS="-C target-cpu=$RUST_CPU -C target-feature=$RUST_FEATURES" \
        cargo +nightly build --release --target "$RUST_TARGET"
)

ASSEMBLY_SOURCES=(
    boot/boot.asm
    kernel/gdt_flush.asm
    kernel/idt_load.asm
    kernel/interrupt.asm
    kernel/paging_asm.asm
    kernel/cpu_tests.asm
)
ASSEMBLY_OBJECTS=()
for source in "${ASSEMBLY_SOURCES[@]}"; do
    object="build/$(basename "${source%.asm}").o"
    nasm -f elf32 "$source" -o "$object"
    ASSEMBLY_OBJECTS+=("$object")
done

CFLAGS=(
    -m32 "$C_ARCH" -mno-sse -mno-sse2 -mno-avx -mno-mmx
    -ffreestanding -nostdlib -fno-pie -fno-stack-protector
    -fno-builtin -Wall -Wextra -O2 -Ikernel
)
KERNEL_SOURCES=(
    kernel/kernel.c
    kernel/cpu.c
    kernel/cpu_test.c
    kernel/diagnostics.c
    kernel/arch_tests.c
    kernel/heap_test.c
    kernel/paging_test.c
    kernel/memory_test.c
    kernel/vfs_test.c
    kernel/memory_funcs.c
    kernel/string.c
    kernel/gdt.c
    kernel/idt.c
    kernel/pic.c
    kernel/serial.c
    kernel/paging.c
    kernel/interrupt_handlers.c
    kernel/irq.c
    kernel/heap.c
)
KERNEL_OBJECTS=()
for source in "${KERNEL_SOURCES[@]}"; do
    object="build/$(basename "${source%.c}").o"
    gcc "${CFLAGS[@]}" -DCAELUM_REQUIRE_I3_FEATURES="$REQUIRE_I3_FEATURES" \
        -c "$source" -o "$object"
    KERNEL_OBJECTS+=("$object")
done

CXXFLAGS=(
    -m32 "$C_ARCH" -mno-sse -mno-sse2 -mno-avx -mno-mmx
    -ffreestanding -nostdlib -fno-pie -fno-stack-protector
    -fno-exceptions -fno-rtti -fno-builtin -Wall -Wextra -O2
)
g++ "${CXXFLAGS[@]}" -c kernel/diag_abi.cpp -o build/diag_abi.o

RUST_LIB="rust_module/target/$RUST_TARGET/release/librust_module.a"
LIBGCC="$(gcc -m32 -print-libgcc-file-name)"
if [[ ! -f "$LIBGCC" ]]; then
    printf 'BUILD|ERROR|missing_32bit_libgcc|%s\n' "$LIBGCC" >&2
    exit 2
fi

ld -m elf_i386 -T kernel/linker.ld -o build/caelum.elf \
    "${ASSEMBLY_OBJECTS[@]}" "${KERNEL_OBJECTS[@]}" \
    build/diag_abi.o "$RUST_LIB" "$LIBGCC"

printf '%s\n' "$PROFILE" > build/profile
printf 'BUILD|PASS|build/caelum.elf|profile=%s\n' "$PROFILE"
