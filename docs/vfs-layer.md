# In-memory VFS

The diagnostic kernel links a small Rust VFS backed by fixed arrays. `MemFs`
holds at most eight entries; each file has a 512-byte data buffer. The
filesystem is reset before the tests start. It has no disk backend, persistence,
mount tree, or path traversal.

The Rust traits define lookup, creation, removal, listing, and node
read/write operations. The current C boundary is narrower: it exposes reset,
create, read, and write by name. The boundary accepts regular-file and
directory type values; the diagnostic uses one regular file. Names are
UTF-8 byte sequences passed with an explicit length. Empty names, names over
255 bytes, and names containing `/` are rejected.

The diagnostic creates `diagnostic`, writes `read-write-check`, reads the
bytes back, compares the length and contents, rejects a duplicate name, and
checks that a 513-byte operation is refused. C-facing reads and writes use
offset zero. This exercises the path used by the kernel today; it does not
prove directory hierarchies, persistent storage, device-backed I/O, or the
full Rust trait surface.

The six `vfs.*` test identifiers and their protocol records are listed in the
[diagnostics reference](diagnostics.md). FFI pointer and length rules are in
[type compatibility](abi/type-compatibility.md).
