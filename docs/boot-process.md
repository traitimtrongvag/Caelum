# Boot and diagnostic flow

Caelum enters through the Multiboot v1 header and `_start` in
[`boot/boot.asm`](../boot/boot.asm). The stub sets up a 32 KiB stack and passes
the Multiboot magic and information pointer to `kernel_main`. The kernel checks
the magic; it currently ignores the information pointer, including the memory
map.

`kernel_main` disables interrupts before touching the hardware. It brings up
COM1 and starts the diagnostic stream, then checks the boot magic, loads the
GDT and IDT, and initializes the CPU. CPU setup checks CPUID requirements and,
when supported, configures x87/SSE state before the first call into Rust.

Next the kernel remaps the PIC to vectors `0x20` and `0x28`, masks every PIC
line, enables paging, initializes the fixed heap and Rust page allocator, and
resets the in-memory VFS. It then runs the CPU, architecture, heap, paging,
memory, VFS, and ABI test groups in that order. The VFS reset is part of the
boot path, but it does not currently have its own initialization result
record.

The kernel reports through COM1 only. After all groups finish, it writes a
status code to QEMU's `isa-debug-exit` device. Ordinary test failures do not
stop later groups; an initialization failure, exception, or unexpected IRQ
ends the run as `BOOT_FAIL`. The runner translates the QEMU exit code into a
useful host status. See the [diagnostic protocol](diagnostics.md) for the
record formats.
