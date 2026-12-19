# Build and run

`build.sh` is the canonical build path. It compiles the freestanding
32-bit Multiboot kernel and writes `build/caelum.elf`, then records the
selected profile in `build/profile`. Make and CMake call that same script;
they do not maintain separate source lists or compiler settings.

## Requirements

Install NASM; GCC and G++ with 32-bit multilib support; GNU binutils,
including `ld`; Rust nightly with the `i586-unknown-linux-gnu` and
`i686-unknown-linux-gnu` targets; Python 3; and `qemu-system-i386`. GNU Make
or CMake is needed only if you prefer those front ends. `cppcheck` is used by
the GitHub Actions static-analysis job, but is not needed to build or run the
kernel.

## CPU profiles

| Profile | Rust target and baseline | Runtime CPU check | QEMU model |
| --- | --- | --- | --- |
| `generic` | i586; SSE and newer vector code generation disabled | Does not require SSE | `pentium` |
| `i3-4005u` | i686 plus SSE through SSE4.2; AVX disabled | Requires FPU, CX8, CMOV, FXSR, SSE, SSE2, SSE3, SSSE3, SSE4.1, and SSE4.2 | `Haswell` |

The `i3-4005u` name describes the selected feature set, not a check of the
processor's marketing name. The kernel checks the required CPUID bits at
runtime. Both profiles use C and C++ code built without SSE, SSE2, AVX, or
MMX; the target-specific Rust library is the part compiled with the selected
SSE features.

## Build and test

Build one profile directly:

```sh
bash build.sh generic
bash build.sh i3-4005u
```

For the full local workflow, use Make:

```sh
make PROFILE=generic test
make PROFILE=i3-4005u test
```

Each command builds the kernel, runs host-side status and runner regressions,
then boots the selected profile in QEMU. The i3 profile also runs rejection
checks using a Pentium model and a Haswell model with CMOV masked.

CMake offers the same diagnostic target:

```sh
cmake -S . -B cmake-build -DCAELUM_PROFILE=i3-4005u
cmake --build cmake-build --target diagnostics
```

The CMake build directory stores CMake's metadata; the kernel artifacts still
go under the repository's `build/` directory because `build.sh` owns the
actual compilation.

## Running and debugging

After building, run the recorded profile with:

```sh
bash run.sh
```

You can pass `generic` or `i3-4005u` explicitly. The runner rejects a requested
profile that does not match `build/profile`. It starts a 64 MiB QEMU PC machine
and uses `isa-debug-exit` to collect the kernel's final result. Serial data is
streamed to the terminal and saved to `build/diagnostics.log`; QEMU stderr is
saved to `build/diagnostics.qemu.stderr.log`.

The default QEMU timeout is 30 seconds. Set
`CAELUM_QEMU_TIMEOUT_SECONDS`, `CAELUM_QEMU_KILL_GRACE_SECONDS`, or
`CAELUM_PROGRESS_INTERVAL_SECONDS` to change the run timeout, shutdown grace
period, or progress interval. `CAELUM_QEMU_BIN` selects another QEMU
executable. All time values must be finite and greater than zero.

To start QEMU paused with its GDB server on port `1234`, build the profile and
run the matching command:

```sh
bash debug.sh generic
# or
bash debug.sh i3-4005u
```

`make PROFILE=generic debug` and `make PROFILE=i3-4005u debug` are equivalent
front ends. The debugger target is useful when a boot check fails before
serial output can tell the whole story. Exit-status meanings and test records
are in the [diagnostics reference](diagnostics.md).
