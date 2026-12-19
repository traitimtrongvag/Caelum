#include "diagnostics.h"
#include "gdt.h"
#include "idt.h"

void arch_tests(void) {
    diagnostics_test_result("arch.gdt.descriptors", gdt_descriptors_valid(), 1);
    diagnostics_test_result("arch.idt.exception_gate", idt_gate_present(14), 1);
    diagnostics_test_result("arch.idt.timer_irq_gate", idt_gate_present(32), 1);
    diagnostics_test_result("arch.idt.keyboard_irq_gate", idt_gate_present(33), 1);
}
