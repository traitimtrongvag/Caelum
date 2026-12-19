#include <stdint.h>

#include "diagnostics.h"
#include "cpu.h"
#include "gdt.h"
#include "idt.h"
#include "paging.h"
#include "heap.h"
#include "pic.h"
#include "port.h"
#include "serial.h"
#include "vfs.h"

extern void irq_install(void);
extern void rust_memory_init(void);
extern void cpu_tests(void);
extern uint32_t rust_get_total_memory(void);
extern uint32_t rust_get_free_memory(void);
extern void arch_tests(void);
extern void heap_test(void);
extern void paging_test(void);
extern void memory_test(void);
extern void vfs_test(void);
extern uint32_t caelum_cpp_probe(uint32_t value);

void kernel_main(uint32_t magic, void* multiboot_info) {
    (void)multiboot_info;
    __asm__ volatile("cli");

    int serial_ready = serial_init();
    diagnostics_start();
    diagnostics_init_start("serial");
    if (!diagnostics_init_result("serial", serial_ready, 1)) {
        diagnostics_finish();
    }
    diagnostics_init_start("multiboot");
    if (!diagnostics_init_result("multiboot", magic == 0x2BADB002U, 1)) {
        diagnostics_finish();
    }

    diagnostics_init_start("gdt");
    gdt_install();
    if (!diagnostics_init_result("gdt", gdt_is_active(), 1)) {
        diagnostics_finish();
    }

    diagnostics_init_start("idt");
    idt_install();
    if (!diagnostics_init_result("idt", idt_is_active(), 1)) {
        diagnostics_finish();
    }

    diagnostics_init_start("cpu");
    int cpu_ready = cpu_initialize();
    diagnostics_cpu_features(cpu_get_features());
    if (!diagnostics_init_result("cpu", cpu_ready, 1)) {
        diagnostics_finish();
    }

    diagnostics_init_start("irq");
    irq_install();
    if (!diagnostics_init_result(
            "irq",
            idt_gate_present(32) && idt_gate_present(33)
                && inb(PIC1_DATA) == 0xFF && inb(PIC2_DATA) == 0xFF,
            1)) {
        diagnostics_finish();
    }

    diagnostics_init_start("paging");
    paging_init();
    if (!diagnostics_init_result("paging", paging_is_active(), 1)) {
        diagnostics_finish();
    }

    diagnostics_init_start("heap");
    heap_init();
    if (!diagnostics_init_result("heap", heap_get_used() == 0 && heap_get_free() > 0, 1)) {
        diagnostics_finish();
    }

    diagnostics_init_start("rust_memory");
    rust_memory_init();
    if (!diagnostics_init_result(
            "rust_memory",
            rust_get_total_memory() == 4U * 1024U * 1024U
                && rust_get_free_memory() == 4U * 1024U * 1024U,
            1)) {
        diagnostics_finish();
    }

    rust_vfs_init();
    diagnostics_group_start("cpu");
    cpu_tests();
    diagnostics_group_finish("cpu");
    diagnostics_group_start("arch");
    arch_tests();
    diagnostics_group_finish("arch");
    diagnostics_group_start("heap");
    heap_test();
    diagnostics_group_finish("heap");
    diagnostics_group_start("paging");
    paging_test();
    diagnostics_group_finish("paging");
    diagnostics_group_start("memory");
    memory_test();
    diagnostics_group_finish("memory");
    diagnostics_group_start("vfs");
    vfs_test();
    diagnostics_group_finish("vfs");
    diagnostics_group_start("abi");
    diagnostics_test_result(
        "abi.c_cpp_roundtrip",
        caelum_cpp_probe(0x12345678U) == (0x12345678U ^ 0xCA31C0DEU),
        1
    );
    diagnostics_group_finish("abi");

    diagnostics_finish();
}
