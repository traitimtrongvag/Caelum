# Kernel core

`kernel/kernel.c` owns the boot sequence. It brings up only what the diagnostic
run needs: serial output, descriptor tables, CPU state, masked IRQ plumbing,
paging, the fixed heap, and the Rust page allocator. There is no console or
shell layer sitting between a failure and the serial log.

The test modules are deliberately small and report through
`kernel/diagnostics.c`. That module owns record formatting, test and
initialization counts, group summaries, and the final QEMU exit code. This
keeps the wire format in one place; an individual test says whether its
assertion passed, not how the runner should parse it.

The C kernel calls into a Rust static library for page allocation and the
in-memory VFS. A tiny C++ function is included to exercise one C-to-C++ ABI
call. The cross-language boundary is narrow and uses fixed-width values and
pointer-plus-length arguments; see the
[calling-convention notes](abi/calling-conventions.md) and
[FFI type notes](abi/type-compatibility.md).

The boot order and failure paths are described in the
[boot-flow page](boot-process.md). The [diagnostic reference](diagnostics.md)
is the source of truth for records and test identifiers.
