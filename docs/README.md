# Documentation

Start with the page that matches the question; these notes are meant to be
useful references, not a second copy of the README.

## Getting started

- [Build and test](build-system.md) — prerequisites, profiles, commands, and
  runner settings.
- [Boot flow](boot-process.md) — what runs from `_start` through the final
  QEMU exit.
- [Diagnostic protocol](diagnostics.md) — serial records, test identifiers,
  skip behavior, and host exit statuses.

## Internals

- [Kernel core](kernel-core.md) — module boundaries and the diagnostic path.
- [Memory layout](memory-layout.md) — fixed regions used by this kernel.
- [Paging](virtual-memory.md) — identity mapping and the mapping test.
- [Interrupt coverage](interrupt-handling.md) — installed gates, masks, and
  what is deliberately not exercised.
- [Rust integration](rust-integration.md) — the page allocator and Rust FFI.
- [VFS](vfs-layer.md) — the small in-memory filesystem and its test.
- [Calling conventions](abi/calling-conventions.md) — the 32-bit System V ABI
  at the C, C++, and Rust boundaries.
- [FFI types](abi/type-compatibility.md) — pointers, lengths, and return values
  used by the current interfaces.

## Scope

- [Limitations](limitations.md) — fixed assumptions and unverified behavior.
