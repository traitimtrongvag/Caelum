# Memory layout

The linker places the kernel at physical address `0x00100000`. The boot stub
reserves a 32 KiB stack in BSS. Paging identity-maps the first 32 MiB, which
covers the linked kernel, its static page tables, and the fixed test regions.

| Region | Address range | Size |
| --- | --- | --- |
| Kernel heap | `0x00600000`–`0x006FFFFF` | 1 MiB |
| Rust page pool | `0x00800000`–`0x00BFFFFF` | 4 MiB (1024 pages) |
| Page size | — | 4096 bytes |

The paging test maps virtual `0x02000000` to physical `0x01000000`; the latter
is also within the identity-mapped RAM window. The QEMU runner supplies 64 MiB
so these fixed addresses are backed by memory.

The kernel does not parse the Multiboot memory map or size these regions from
available RAM. The layout is a test configuration, not a general memory
discovery mechanism. See [paging details](virtual-memory.md) and the
[limitations](limitations.md) before changing any of these addresses.
