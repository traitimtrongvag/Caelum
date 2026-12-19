# Caelum

Caelum is a lightweight diagnostic and regression-testing kernel for 32-bit x86.

## Purpose

Caelum boots a small freestanding kernel, checks core initialization, runs deterministic subsystem tests, and reports results over serial so regressions can be detected in QEMU and CI.

## Diagnostics

- Validates the Multiboot entry state, GDT, IDT, masked IRQ setup, paging, heap, and Rust page allocator initialization.
- Detects CPU features and verifies early SSE/FPU state setup before entering Rust code.
- Tests GDT/IDT descriptors, heap allocation, page-table mapping, Rust page allocation, in-memory VFS behavior, and the C/C++ ABI boundary.
- Emits stable `CAELUM|...` records; the complete protocol and limits are in [`docs/diagnostics.md`](docs/diagnostics.md).

## Architecture and limitations

The kernel uses a Multiboot v1 entry and has two 32-bit x86 profiles: `generic` targets i586 and does not require SSE, while `i3-4005u` targets an Intel Core i3-4005U-compatible SSE4.2 feature set with AVX disabled. Memory uses fixed physical ranges and does not consume the Multiboot RAM map; the test VFS is in-memory. Interrupt delivery, scheduler context switching, user processes, and syscalls are not validated by v0.1.0.

## Prerequisites

NASM, GCC/G++, GNU binutils (including `ld`), Rust nightly with the
`i586-unknown-linux-gnu` and `i686-unknown-linux-gnu` targets, Python 3, and QEMU
`qemu-system-i386`. GNU Make and CMake are optional front ends.

## Build and run

```sh
bash build.sh generic
bash run.sh

bash build.sh i3-4005u
bash run.sh
```

The runner reads the profile recorded by the build and selects QEMU's
`pentium` or `Haswell` CPU model respectively. Serial output streams to the
terminal and `build/diagnostics.log`; progress appears on stderr. It returns 0
for PASS, 1 for test failure, 2 for kernel initialization failure, or 3 for a
QEMU/harness error. Ctrl+C stops and reaps QEMU while preserving the log. Make
accepts `PROFILE=generic` or `PROFILE=i3-4005u`; CMake accepts
`-DCAELUM_PROFILE=generic` or `-DCAELUM_PROFILE=i3-4005u`.

## Status

The project is under development toward v0.1.0. The checks listed above are implemented; scheduler context switching and other excluded subsystems remain unverified.
