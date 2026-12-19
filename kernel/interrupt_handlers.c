#include <stdint.h>
#include "pic.h"
#include "port.h"
#include "diagnostics.h"

typedef struct {
    uint32_t gs, fs, es, ds;
    uint32_t edi, esi, ebp, esp, ebx, edx, ecx, eax;
    uint32_t int_no, err_code;
    uint32_t eip, cs, eflags, useresp, ss;
} registers_t;

void isr_handler(registers_t* regs) {
    if (regs->int_no < 32) {
        diagnostics_exception(regs->int_no, regs->eip, regs->err_code);
    }
}

void irq_handler(registers_t* regs) {
    if (regs->int_no >= 40) {
        outb(PIC2_COMMAND, PIC_EOI);
    }
    outb(PIC1_COMMAND, PIC_EOI);
    diagnostics_unexpected_irq(regs->int_no);
}
