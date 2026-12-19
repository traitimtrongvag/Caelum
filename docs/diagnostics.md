# Diagnostic Protocol

Caelum emits newline-terminated, pipe-delimited ASCII records on COM1. Fields
contain no pipe characters. The protocol is intended to remain stable within
the v0.1 series.

```text
CAELUM|BOOT|START|0.1.0|x86-32
CAELUM|INIT|START|<stage>
CAELUM|INIT|PASS|<stage>|0
CAELUM|GROUP|START|<group>
CAELUM|TEST|PASS|<id>|0
CAELUM|TEST|FAIL|<id>|<failure-code>
CAELUM|TEST|SKIP|<id>|<reason>
CAELUM|GROUP|PASS|<group>|passed=<n>|failed=<n>|skipped=<n>
CAELUM|SUMMARY|tests=<count>|failed=<count>|init_failed=<count>
CAELUM|RESULT|PASS
```

Initialization stages include `serial`, `multiboot`, `gdt`, `idt`, `cpu`, `irq`,
`paging`, `heap`, and `rust_memory`. CPU feature detection emits a
`CAELUM|CPU|FEATURES|...` record with CPUID-reported FPU, CX8, CMOV, FXSR, and
SSE capabilities plus whether OS SSE state is enabled. The CPU stage enables
x87/SSE state only when CPUID reports the necessary support. Initialization
failures stop the test run and finish with `CAELUM|RESULT|BOOT_FAIL`.
Exceptions and unexpected IRQs emit a `CAELUM|FAULT|...` record and also
produce `BOOT_FAIL`. Test group summaries and SKIP records are emitted where a
test is unavailable on the active CPU profile.

Implemented test identifiers:

- Architecture tables: `arch.gdt.descriptors`, `arch.idt.exception_gate`,
  `arch.idt.timer_irq_gate`, `arch.idt.keyboard_irq_gate`
- CPU: `arch.cpu.feature_detection`; `arch.cpu.sse_init` and
  `arch.cpu.fpu_mxcsr_state` when SSE is present;
  `arch.cpu.sse2_instruction` when SSE2 is available
- Heap: `mem.heap.alloc_nonzero`, `mem.heap.allocations_nonoverlap`,
  `mem.heap.free_block_reused`, `mem.heap.zero_size_rejected`,
  `mem.heap.realloc_preserves_data`, `mem.heap.realloc_null_allocates`,
  `mem.heap.allocations_released`
- Paging: `mem.paging.directory_active`, `mem.paging.map_translation`,
  `mem.paging.mapped_read_write`, `mem.paging.offset_preserved`,
  `mem.paging.unaligned_map_rejected`, `mem.paging.unmap`,
  `mem.paging.unmapped_absent`, `mem.paging.unmapped_high_absent`
- Rust page allocator: `mem.page.allocate_valid`, `mem.page.read_write`,
  `mem.page.double_free_ignored`, `mem.page.reuse_unique`,
  `mem.page.free_restores_count`
- VFS: `vfs.create`, `vfs.write`, `vfs.read`, `vfs.data_matches`,
  `vfs.duplicate_rejected`, `vfs.write_limit_rejected`
- C/C++ ABI: `abi.c_cpp_roundtrip`

`bash run.sh` streams serial output to the terminal while preserving the raw
bytes in `build/diagnostics.log`. Runner progress and per-stage PASS/FAIL/SKIP
records are printed to stderr. QEMU stderr is also saved to
`build/diagnostics.qemu.stderr.log`. The runner maps QEMU's isa-debug-exit codes
to host statuses: 0 means diagnostic PASS, 1 means test FAIL, 2 means kernel
BOOT_FAIL, and 3 means a QEMU, timeout, or harness error. QEMU has a 30-second
default timeout, configurable with `CAELUM_QEMU_TIMEOUT_SECONDS`. Ctrl+C stops the QEMU process
group, waits for QEMU, and preserves captured logs.
