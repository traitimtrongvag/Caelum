# What Caelum does not claim

Caelum's boundary is intentionally small: it is a 32-bit x86 diagnostic
kernel, not a general-purpose OS waiting for a nicer README. Its supported
workflow boots the Multiboot v1 image in QEMU's PC machine with 64 MiB of
memory. Validation so far is QEMU TCG; there is no bare-metal or physical
hardware result to report.

## Hardware and CPU state

The runtime checks and instruction probes cover the required CPUID features
and the FPU/SSE setup used by the selected profile. They do not prove that
every processor matching a profile behaves identically. AVX stays disabled:
the kernel does not manage XSAVE/OSXSAVE state.

The diagnostic run keeps interrupts disabled. There is no x87/SSE state
preservation across interrupt handlers or context switches, so enabling
interrupt delivery or task switching would require new state-management work
before those paths could safely use floating-point or vector instructions.
The installed exception and IRQ gates are not evidence that interrupt
delivery, recovery, PIC EOI handling, or device drivers have been tested.

## Memory and services

Memory ranges are fixed in the kernel. Paging identity maps the first 32 MiB;
the heap and Rust page pool have hard-coded locations; and the Multiboot
memory map is ignored. A machine with a different layout is not discovered or
validated automatically.

The Rust VFS is an in-memory test fixture with fixed capacities. It has no
block-device backend or persistence. Caelum does not currently implement a
scheduler, context switching, user processes, system calls, networking, or a
complete driver ecosystem.

## Failure reporting

Most initialization failures, test failures, exceptions, and unexpected IRQs
produce structured serial records and a distinct result. A Rust panic is an
exception to that rule: the current panic handler spins without printing a
panic record, so the QEMU runner eventually reports a timeout. The
[diagnostics reference](diagnostics.md) describes the records and the
[boot-flow page](boot-process.md) describes where initialization checks run.
