# Diagnostic protocol

The kernel writes newline-delimited ASCII records to COM1. In practice the
serial driver ends each record with CRLF. Records use `|` between fields and
the current identifiers and statuses contain no pipe characters. The protocol
is intended to stay stable within the v0.1 line so a small host script can
read it without learning how the kernel is built.

## What a run looks like

The first record is:

```text
CAELUM|BOOT|START|0.1.0|x86-32
```

Initialization stages produce `INIT|START`, then `INIT|PASS` or `INIT|FAIL`.
The CPU stage also emits the CPUID and OS-enabled feature bits. Test groups
announce their start and finish, and each assertion gets its own result.

```text
CAELUM|INIT|START|cpu
CAELUM|CPU|FEATURES|cpuid=1|fpu=1|cx8=1|cmov=1|fxsr=1|sse=1|sse2=1|sse3=1|ssse3=1|sse4_1=1|sse4_2=1|os_sse=1
CAELUM|INIT|PASS|cpu|0
CAELUM|GROUP|START|cpu
CAELUM|TEST|PASS|arch.cpu.feature_detection|0
CAELUM|GROUP|PASS|cpu|passed=4|failed=0|skipped=0
CAELUM|SUMMARY|tests=35|failed=0|init_failed=0
CAELUM|RESULT|PASS
```

That is a representative successful i3-profile excerpt, not a promise that
every CPU reports the same feature bits. `generic` may emit `SKIP` for SSE
tests; skipped tests are counted in the group summary, not in the top-level
`tests` total.

## Result meanings

| Record | Meaning |
| --- | --- |
| `CAELUM|RESULT|PASS` | Initialization and executed tests succeeded |
| `CAELUM|RESULT|FAIL` | At least one test failed; later test groups still ran |
| `CAELUM|RESULT|BOOT_FAIL` | Initialization failed, or a fatal exception/unexpected IRQ occurred |

Initialization failures stop the test run. Test failures do not: the kernel
collects the remaining results, prints a summary, then exits as failed.
Exceptions include vector, instruction pointer, and error code in a `FAULT`
record; the instruction pointer and error code are printed in hexadecimal.
Unexpected IRQs report their vector and also end the run as
`BOOT_FAIL`. Interrupts are disabled during the normal diagnostic workflow;
these fault records are not evidence of working device-interrupt handling.

The kernel writes to QEMU's `isa-debug-exit` device. The runner translates the
QEMU result into a host process status:

| Host status | Meaning |
| --- | --- |
| `0` | Diagnostic PASS |
| `1` | Kernel test failure |
| `2` | Kernel initialization failure |
| `3` | QEMU, timeout, or runner/harness error |

QEMU's raw exit values are not the host status: the runner checks both the
emulator result and the final serial record before returning.

## Initialization checks

The kernel reports these stages in order:

`serial`, `multiboot`, `gdt`, `idt`, `cpu`, `irq`, `paging`, `heap`, and
`rust_memory`.

These are checks of setup, not claims that each subsystem works in every
condition. The Multiboot stage checks the boot magic; the information pointer
and memory map are not consumed. Paging checks that CR0.PG and CR3 reflect the
kernel's directory. The IRQ stage checks selected IDT gates and that both PIC
masks are `0xFF`.

## Test identifiers

The identifiers are the contract for individual diagnostic assertions.
Failure code `1` is currently used for failed kernel assertions.

| Group | Identifiers and what they check |
| --- | --- |
| CPU | `arch.cpu.feature_detection` checks basic feature relationships. `arch.cpu.sse_init` executes an SSE probe when available; `arch.cpu.fpu_mxcsr_state` checks the x87 control word and MXCSR; `arch.cpu.sse2_instruction` executes an SSE2 probe when available. |
| Architecture | `arch.gdt.descriptors` checks the null and flat GDT descriptors, accounting for the CPU-set accessed bit. The `arch.idt.*_gate` checks confirm representative gates are present with the expected selector; they do not invoke the handlers. |
| Heap | `mem.heap.alloc_nonzero`, `mem.heap.allocations_nonoverlap`, `mem.heap.free_block_reused`, `mem.heap.zero_size_rejected`, `mem.heap.realloc_preserves_data`, `mem.heap.realloc_null_allocates`, and `mem.heap.allocations_released` cover allocation, reuse, reallocation, and accounting. |
| Paging | `mem.paging.directory_active`, `mem.paging.map_translation`, `mem.paging.mapped_read_write`, `mem.paging.offset_preserved`, `mem.paging.unaligned_map_rejected`, `mem.paging.unmap`, `mem.paging.unmapped_absent`, and `mem.paging.unmapped_high_absent` exercise mapping, translation, access, and unmapping. |
| Physical pages | `mem.page.allocate_valid`, `mem.page.read_write`, `mem.page.double_free_ignored`, `mem.page.reuse_unique`, and `mem.page.free_restores_count` exercise the Rust page pool. |
| VFS | `vfs.create`, `vfs.write`, `vfs.read`, `vfs.data_matches`, `vfs.duplicate_rejected`, and `vfs.write_limit_rejected` cover the small in-memory test path. |
| ABI | `abi.c_cpp_roundtrip` checks one C-to-C++ call and its return value. It is a focused ABI probe, not a general interoperability test. |

The paging behavioral test maps virtual address `0x02000000` to physical
`0x01000000`, checks an access, restores the word it changed, and unmaps the
page. The physical-page test writes to the first and last words of one
allocated page, clears them, and checks reuse and accounting. These tests run
with the fixed memory assumptions described in [memory layout](memory-layout.md).

## Logs and runner output

Run diagnostics with `bash run.sh`. The runner streams raw serial output to
stdout and saves it to `build/diagnostics.log`. Its progress and parsed
PASS/FAIL/SKIP summaries go to stderr, so they do not alter the serial
protocol. QEMU's own stderr is saved separately as
`build/diagnostics.qemu.stderr.log`.

The default timeout is 30 seconds. It can be changed with
`CAELUM_QEMU_TIMEOUT_SECONDS`; the runner also accepts
`CAELUM_QEMU_KILL_GRACE_SECONDS`, `CAELUM_PROGRESS_INTERVAL_SECONDS`, and
`CAELUM_QEMU_BIN`. Details and build commands are in the
[build guide](build-system.md).
