#include "diagnostics.h"
#include "cpu.h"
#include "port.h"
#include "serial.h"
#include "cpu.h"

#define QEMU_EXIT_PORT       0x00F4
#define QEMU_EXIT_PASS       0x10
#define QEMU_EXIT_TEST_FAIL  0x11
#define QEMU_EXIT_BOOT_FAIL  0x12

static uint32_t test_count;
static uint32_t test_failures;
static uint32_t init_failures;
static uint32_t group_test_count;
static uint32_t group_failures;
static uint32_t group_skips;

static void write_code(uint32_t code) {
    serial_write_dec(code);
}

void diagnostics_start(void) {
    test_count = 0;
    test_failures = 0;
    init_failures = 0;
    serial_write("CAELUM|BOOT|START|0.1.0|x86-32\n");
}

void diagnostics_init_start(const char* id) {
    serial_write("CAELUM|INIT|START|");
    serial_write(id);
    serial_putchar('\n');
}

void diagnostics_cpu_features(uint32_t features) {
    serial_write("CAELUM|CPU|FEATURES|cpuid=");
    serial_write_dec((features & CPU_FEATURE_CPUID) != 0);
    serial_write("|fpu=");
    serial_write_dec((features & CPU_FEATURE_FPU) != 0);
    serial_write("|cx8=");
    serial_write_dec((features & CPU_FEATURE_CX8) != 0);
    serial_write("|cmov=");
    serial_write_dec((features & CPU_FEATURE_CMOV) != 0);
    serial_write("|fxsr=");
    serial_write_dec((features & CPU_FEATURE_FXSR) != 0);
    serial_write("|sse=");
    serial_write_dec((features & CPU_FEATURE_SSE) != 0);
    serial_write("|sse2=");
    serial_write_dec((features & CPU_FEATURE_SSE2) != 0);
    serial_write("|sse3=");
    serial_write_dec((features & CPU_FEATURE_SSE3) != 0);
    serial_write("|ssse3=");
    serial_write_dec((features & CPU_FEATURE_SSSE3) != 0);
    serial_write("|sse4_1=");
    serial_write_dec((features & CPU_FEATURE_SSE41) != 0);
    serial_write("|sse4_2=");
    serial_write_dec((features & CPU_FEATURE_SSE42) != 0);
    serial_write("|os_sse=");
    serial_write_dec((features & CPU_FEATURE_OS_SSE) != 0);
    serial_putchar('\n');
}

void diagnostics_group_start(const char* id) {
    group_test_count = 0;
    group_failures = 0;
    group_skips = 0;
    serial_write("CAELUM|GROUP|START|");
    serial_write(id);
    serial_putchar('\n');
}

void diagnostics_group_finish(const char* id) {
    serial_write("CAELUM|GROUP|");
    serial_write(group_failures == 0 ? "PASS|" : "FAIL|");
    serial_write(id);
    serial_write("|passed=");
    serial_write_dec(group_test_count - group_failures);
    serial_write("|failed=");
    serial_write_dec(group_failures);
    serial_write("|skipped=");
    serial_write_dec(group_skips);
    serial_putchar('\n');
}

int diagnostics_init_result(const char* id, int passed, uint32_t failure_code) {
    serial_write("CAELUM|INIT|");
    serial_write(passed ? "PASS|" : "FAIL|");
    serial_write(id);
    serial_putchar('|');
    write_code(passed ? 0 : failure_code);
    serial_putchar('\n');
    if (!passed) {
        init_failures++;
    }
    return passed;
}

void diagnostics_test_result(const char* id, int passed, uint32_t failure_code) {
    test_count++;
    group_test_count++;
    serial_write("CAELUM|TEST|");
    serial_write(passed ? "PASS|" : "FAIL|");
    serial_write(id);
    serial_putchar('|');
    write_code(passed ? 0 : failure_code);
    serial_putchar('\n');
    if (!passed) {
        test_failures++;
        group_failures++;
    }
}

void diagnostics_test_skip(const char* id, const char* reason) {
    group_skips++;
    serial_write("CAELUM|TEST|SKIP|");
    serial_write(id);
    serial_putchar('|');
    serial_write(reason);
    serial_putchar('\n');
}

static void qemu_exit(uint32_t status) __attribute__((noreturn));

static void qemu_exit(uint32_t status) {
    serial_flush();
    __asm__ volatile("cli");
    outl(QEMU_EXIT_PORT, status);
    for (;;) {
        __asm__ volatile("hlt");
    }
}

void diagnostics_exception(uint32_t vector, uint32_t eip, uint32_t error_code) {
    serial_write("CAELUM|FAULT|EXCEPTION|");
    serial_write_dec(vector);
    serial_putchar('|');
    serial_write_hex(eip);
    serial_putchar('|');
    serial_write_hex(error_code);
    serial_putchar('\n');
    init_failures++;
    diagnostics_finish();
}

void diagnostics_unexpected_irq(uint32_t vector) {
    serial_write("CAELUM|FAULT|IRQ|");
    serial_write_dec(vector);
    serial_putchar('\n');
    init_failures++;
    diagnostics_finish();
}

void diagnostics_finish(void) {
    serial_write("CAELUM|SUMMARY|tests=");
    serial_write_dec(test_count);
    serial_write("|failed=");
    serial_write_dec(test_failures);
    serial_write("|init_failed=");
    serial_write_dec(init_failures);
    serial_putchar('\n');

    if (init_failures != 0) {
        serial_write("CAELUM|RESULT|BOOT_FAIL\n");
        qemu_exit(QEMU_EXIT_BOOT_FAIL);
    }
    if (test_failures != 0) {
        serial_write("CAELUM|RESULT|FAIL\n");
        qemu_exit(QEMU_EXIT_TEST_FAIL);
    }

    serial_write("CAELUM|RESULT|PASS\n");
    qemu_exit(QEMU_EXIT_PASS);
}
