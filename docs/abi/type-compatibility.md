# FFI type compatibility

The current C/Rust/C++ boundary is made of functions, fixed-width integers,
and pointer-plus-length buffers. No Rust struct or enum is passed by value
across the boundary. That is a useful constraint: matching one word is easier
than debugging three languages' opinions about padding.

## Integer and pointer types

The kernel targets 32-bit x86, so pointers, C `size_t`, and Rust `usize` are
32 bits. Prefer explicit-width integers when a value's width is part of the
interface:

| C type | Rust type | Width here |
| --- | --- | --- |
| `uint8_t` | `u8` | 8 bits |
| `int32_t` | `i32` | 32 bits |
| `uint32_t` | `u32` | 32 bits |
| `size_t` | `usize` | 32 bits |

The same fixed-width declarations apply in C++. A pointer returned by
`rust_allocate_page()` is represented as a `uint32_t` physical address, not a
host pointer.

## Buffers and names

The VFS receives a byte pointer and a length. Names are UTF-8 bytes with an
explicit byte count; they are not required to end in NUL. The Rust side checks
that pointers are non-null, checks the allowed lengths, and validates names as
UTF-8. It cannot verify that a caller's pointer actually refers to mapped,
readable memory. Writes copy input bytes into the fixed file buffer, and reads
copy into the caller-provided buffer. The VFS does not retain those pointers
after the call returns.

The caller still owns the safety obligation: each non-null pointer must refer
to a valid region of memory at least as large as the associated length.
`rust_vfs_read()` expects writable memory for its output buffer.

## Return values and layouts

The VFS API uses `int32_t`: creation returns `0` on success and `-1` on
failure; reads and writes return a byte count or `-1`. The page allocator
returns a `uint32_t` address, with `0` meaning that the pool is exhausted.
These are explicit interface conventions, not C or Rust `bool` values.

If a future interface passes a struct by value or through a pointer, define
the layout deliberately and use Rust `#[repr(C)]`; then verify its size and
alignment against the C declaration. The current FFI does not need such a
shared struct. See the [calling convention notes](calling-conventions.md) for
the function-call ABI.
