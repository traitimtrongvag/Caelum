# Interrupt coverage

The IDT contains gates for the 32 x86 exception vectors. `irq_install()` also
remaps the 8259 PIC to vectors `0x20` through `0x2F` and installs 16 IRQ gates.
It masks both PICs, and the boot path never executes `sti`, so normal hardware
interrupt delivery remains off during diagnostics.

The architecture checks confirm the IDT is loaded and inspect representative
exception, timer, and keyboard gate fields. The IRQ initialization check
confirms that the timer and keyboard gates exist and both PIC masks read back
as `0xFF`. Those checks establish setup only; the tests do not trigger an
exception or deliver an IRQ.

If a synchronous exception does occur, the assembly stub saves registers and
passes the vector, instruction pointer, and error code to the C handler. An
unexpected IRQ is acknowledged at the PIC and reported as a fatal diagnostic
fault. The records are:

```text
CAELUM|FAULT|EXCEPTION|<vector>|<eip>|<error>
CAELUM|FAULT|IRQ|<vector>
```

Either condition ends with `CAELUM|RESULT|BOOT_FAIL`. Handler recovery, PIC
EOI behavior under real delivery, and timer or keyboard drivers are outside
the tested scope. The [diagnostic reference](diagnostics.md) describes the
result records; [limitations](limitations.md) explains why delivery stays
disabled.
