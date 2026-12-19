# Scope and Limitations

The v0.1.0 target is a Multiboot v1, 32-bit x86 kernel run on QEMU's PC
machine with 64 MiB of RAM. The generic profile targets i586; the i3-4005U
profile targets i686 plus verified SSE features. Only the diagnostic boot
path is part of the release workflow.

The test suite verifies initialization state and explicit behavior listed in
diagnostics.md. It does not exercise hardware IRQ delivery, context switching,
user mode, system calls, device drivers, or physical hardware. The former
task/scheduler implementation did not provide a reliable runnable context
switch path and was removed rather than reported as passing.

The `generic` build uses an i586 Rust target without SSE code generation.
The `i3-4005u` profile requires CPUID-reported FPU, CX8, CMOV, FXSR, and SSE
through SSE4.2, enables CR0/CR4 SSE support before calling Rust, and explicitly
disables AVX and AVX-dependent code generation. The kernel currently has no
FPU/SSE context switching: interrupts remain disabled during diagnostics.
Future interrupt handlers or task switches must preserve x87/MMX/SSE state
(for example with FXSAVE/FXRSTOR) before using it. AVX remains
unsupported until XSAVE/OSXSAVE state management and per-task extended-state
preservation are implemented.

Memory is fixed-layout: the heap and page allocator use hard-coded ranges,
and no Multiboot memory map is consumed. The Rust VFS is in-memory and has no
disk or persistence support. Build support is Linux-hosted GCC/G++/NASM/Rust
nightly; the former Termux target was removed because it did not build the
same kernel configuration.
