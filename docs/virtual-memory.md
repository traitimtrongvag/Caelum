# Paging

Caelum uses standard two-level 32-bit x86 paging with 4 KiB pages. `paging_init`
sets up a directory and static page tables, marks the first 32 MiB present and
writable, then loads CR3 and sets CR0.PG. The identity map keeps early kernel
addresses usable after paging is enabled.

`paging_map_page()` and `paging_unmap_page()` update one page-table entry and
invalidate that virtual address in the TLB. The current diagnostic maps
`0x02000000` to `0x01000000`, checks the resolved physical address and byte
offset, reads and writes through the virtual address, restores the original
word, and removes the mapping.

That is useful coverage of the mapping path, not a memory-protection suite.
The tests do not exercise user isolation, protection faults, demand paging,
page-table allocation, or reclamation. The static layout and its fixed
addresses are listed in [memory layout](memory-layout.md).
