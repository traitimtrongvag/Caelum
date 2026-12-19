# Caelum

**A lightweight diagnostic and regression-testing kernel for 32-bit x86.**

Caelum boots a small freestanding kernel, checks selected parts of its own
plumbing, and reports what happened over serial. The aim is simple: make
kernel bring-up failures reproducible and useful to a local script or CI job.
There is no shell to get lost in; boot, test, report, exit.

## What it checks

Caelum keeps setup checks separate from tests that exercise behavior:

- Boot checks cover the Multiboot magic, GDT/IDT installation, CPU-profile
  requirements, FPU/SSE state where supported, masked IRQ setup, paging, heap,
  and Rust page-allocator initialization.
- Test groups exercise heap allocation, page mapping and physical-page reuse,
  the in-memory VFS, selected descriptor contents, CPU instructions, and one
  C/C++ ABI call.
- The QEMU runner streams stable `CAELUM|...` serial records, saves the raw
  log, and turns the result into a host exit status.

That makes a failed assertion distinguishable from a kernel that never made
it to the tests.

## Profiles and boundaries

| Profile | Build target | Runtime requirement |
| --- | --- | --- |
| `generic` | i586 | Does not require SSE; QEMU runs the `pentium` model |
| `i3-4005u` | i686 | Requires the configured FPU, CMOV, CX8, FXSR and SSE-through-SSE4.2 feature set; QEMU runs `Haswell` |

Both profiles are 32-bit. AVX is disabled. The kernel uses fixed memory
ranges, does not read the Multiboot memory map, and keeps interrupts disabled
through the diagnostic run. The VFS is in memory only. There is no implemented
scheduler, user mode, system-call layer, persistent filesystem, network stack,
or broad driver set. Validation is QEMU-based; it is not a claim of bare-metal
or physical-hardware support.

## Build and run

You will need NASM; GCC and G++ with 32-bit multilib support; GNU binutils,
including `ld`; Rust nightly with the `i586-unknown-linux-gnu` and
`i686-unknown-linux-gnu` targets; Python 3; and `qemu-system-i386`. GNU Make
and CMake are optional front ends.

Build and run the conservative profile:

```sh
bash build.sh generic
bash run.sh
```

Or build and run the CPU-specific profile:

```sh
bash build.sh i3-4005u
bash run.sh
```

The runner reads the profile recorded by the build. For a build plus the full
diagnostic workflow, use `make PROFILE=generic test` or
`make PROFILE=i3-4005u test`.

Serial records appear on stdout and are saved to `build/diagnostics.log`;
runner progress goes to stderr. Host exit statuses are `0` for PASS, `1` for a
test failure, `2` for a kernel initialization failure, and `3` for a QEMU or
harness error. The detailed record format and current test list live in
[`docs/diagnostics.md`](docs/diagnostics.md).

## Where to go next

- [Documentation map](docs/README.md)
- [Build and test details](docs/build-system.md)
- [Boot flow](docs/boot-process.md)
- [Known limits](docs/limitations.md)
- [Changelog](CHANGELOG.md)

Caelum is under development toward v0.1.0. The checks described here exist;
for what the kernel does not do yet, see the [limitations](docs/limitations.md).
