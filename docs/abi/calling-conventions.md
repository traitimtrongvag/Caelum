# Calling conventions

The kernel is 32-bit x86 and uses the System V i386 C ABI (`cdecl`) at its
compiled language boundaries. The profiles use Rust targets
`i586-unknown-linux-gnu` and `i686-unknown-linux-gnu`; both are 32-bit.

Integer and pointer arguments are passed on the stack, right to left. The
caller removes those arguments after the call. Integer and pointer results
return in `EAX`; 64-bit integer results use `EDX:EAX`. `EAX`, `ECX`, and `EDX`
are caller-saved; `EBX`, `ESI`, `EDI`, and `EBP` are callee-saved. Let GCC,
G++, and Rust generate calls rather than hand-assembling a second ABI.

## Language boundaries

Rust exports the page allocator and VFS entry points with `extern "C"` and
`#[no_mangle]`, for example `rust_allocate_page()` and
`rust_vfs_create(...)`. Their C declarations are in `kernel/vfs.h` or beside
the call sites. C++ exports the diagnostic probe with C linkage:

```cpp
#include <stdint.h>

extern "C" uint32_t caelum_cpp_probe(uint32_t value) {
    return value ^ 0xCA31C0DEU;
}
```

The kernel calls that probe from C and checks its return value in
`abi.c_cpp_roundtrip`. This demonstrates one C-to-C++ call; it is not a
general test of all compiler combinations.

Rust's ordinary symbol names are not a C interface. Use the existing
`extern "C"` exports and matching C prototypes when adding a boundary
function. The associated pointer and type conventions are described in
[FFI type compatibility](type-compatibility.md).

## Inspecting the linked image

From the repository root, `nm build/caelum.elf` lists symbols and
`objdump -d build/caelum.elf` disassembles the kernel. These are useful when a
link succeeds but a symbol name or call target still looks suspicious.
