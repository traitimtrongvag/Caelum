# Rust integration

The Rust crate builds as a `no_std` static library. The C kernel calls a small
set of `extern "C"` functions; fixed arrays back both the page allocator and
the in-memory VFS, so these paths do not depend on Rust's global allocator.

## Physical-page allocator

The allocator manages 1024 pages of 4096 bytes beginning at physical
`0x00800000`. It hands out fresh pages with a bump pointer, then reuses freed
pages from a fixed free list. The C test checks the returned range and
alignment, reads and writes page memory, rejects a duplicate free, observes
reuse, and checks that the free-page count returns to its starting value.

The C-facing functions are:

| Function | Behavior |
| --- | --- |
| `rust_memory_init()` | Resets the allocator counters and free list |
| `rust_allocate_page()` | Returns a physical address, or `0` when the pool is exhausted |
| `rust_free_page(page)` | Returns an eligible page to the free list |
| `rust_get_total_memory()` | Reports the fixed pool size |
| `rust_get_free_memory()` | Reports the count-based free-space estimate |

This is not a general physical-memory manager. It does not consult the
Multiboot map, and its free-list storage is not a concurrent allocator. The
diagnostic kernel runs with interrupts disabled and has no scheduler.

## C boundary and failures

The VFS functions are declared in [`kernel/vfs.h`](../kernel/vfs.h); their
behavior is described in the [VFS note](vfs-layer.md). Names and buffers cross
the boundary as pointers plus explicit lengths, not as Rust `&str` values or
null-terminated strings. The caller must provide valid memory for each
pointer/length pair.

The crate's panic handler currently spins forever without a serial panic
record. A Rust panic therefore appears to the host runner as a timeout, not as
a structured kernel assertion. This limitation is also listed in
[scope and limitations](limitations.md).
