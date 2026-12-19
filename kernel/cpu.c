#include <stdint.h>
#include <cpuid.h>

#include "cpu.h"

#ifndef CAELUM_REQUIRE_I3_FEATURES
#define CAELUM_REQUIRE_I3_FEATURES 0
#endif

#define EFLAGS_ID       (1U << 21)
#define CPUID_FPU       (1U << 0)
#define CPUID_CX8       (1U << 8)
#define CPUID_CMOV      (1U << 15)
#define CPUID_FXSR      (1U << 24)
#define CPUID_SSE       (1U << 25)
#define CPUID_SSE2      (1U << 26)
#define CPUID_SSE3      (1U << 0)
#define CPUID_SSSE3     (1U << 9)
#define CPUID_SSE41     (1U << 19)
#define CPUID_SSE42     (1U << 20)
#define CR0_MP          (1U << 1)
#define CR0_EM          (1U << 2)
#define CR0_TS          (1U << 3)
#define CR0_NE          (1U << 5)
#define CR4_OSFXSR      (1U << 9)
#define CR4_OSXMMEXCPT  (1U << 10)

static int cpuid_available;
static int max_basic_leaf;
static unsigned int feature_ecx;
static int fpu_available;
static int cx8_available;
static int cmov_available;
static int sse_available;
static int sse2_available;
static int fxsr_available;

static int detect_cpuid(void) {
    uint32_t before;
    uint32_t after;
    uint32_t changed;

    __asm__ volatile("pushfl; popl %0" : "=r"(before));
    changed = before ^ EFLAGS_ID;
    __asm__ volatile("pushl %0; popfl" : : "r"(changed) : "cc");
    __asm__ volatile("pushfl; popl %0" : "=r"(after));
    __asm__ volatile("pushl %0; popfl" : : "r"(before) : "cc");
    return ((before ^ after) & EFLAGS_ID) != 0;
}

static uint32_t read_cr0(void) {
    uint32_t value;
    __asm__ volatile("mov %%cr0, %0" : "=r"(value));
    return value;
}

static uint32_t read_cr4(void) {
    uint32_t value;
    __asm__ volatile("mov %%cr4, %0" : "=r"(value));
    return value;
}

static void write_cr0(uint32_t value) {
    __asm__ volatile("mov %0, %%cr0" : : "r"(value) : "memory");
}

static void write_cr4(uint32_t value) {
    __asm__ volatile("mov %0, %%cr4" : : "r"(value) : "memory");
}

int cpu_initialize(void) {
    unsigned int eax;
    unsigned int ebx;
    unsigned int ecx;
    unsigned int edx;

    cpuid_available = detect_cpuid();
    if (!cpuid_available) {
        return !CAELUM_REQUIRE_I3_FEATURES;
    }

    max_basic_leaf = (int)__get_cpuid_max(0, 0);
    if (max_basic_leaf < 1) {
        return !CAELUM_REQUIRE_I3_FEATURES;
    }

    __cpuid(1, eax, ebx, ecx, edx);
    (void)eax;
    (void)ebx;
    feature_ecx = ecx;
    fpu_available = (edx & CPUID_FPU) != 0;
    cx8_available = (edx & CPUID_CX8) != 0;
    cmov_available = (edx & CPUID_CMOV) != 0;
    sse_available = (edx & CPUID_SSE) != 0;
    sse2_available = (edx & CPUID_SSE2) != 0;
    fxsr_available = (edx & CPUID_FXSR) != 0;

#if CAELUM_REQUIRE_I3_FEATURES
    if (!fpu_available || !cx8_available || !cmov_available
        || !sse_available || !sse2_available || !fxsr_available
        || (feature_ecx & (CPUID_SSE3 | CPUID_SSSE3 | CPUID_SSE41 | CPUID_SSE42))
            != (CPUID_SSE3 | CPUID_SSSE3 | CPUID_SSE41 | CPUID_SSE42)) {
        return 0;
    }
#endif

    if (fpu_available && sse_available && fxsr_available) {
        uint32_t cr0 = read_cr0();
        uint32_t cr4 = read_cr4();
        uint32_t mxcsr = 0x1F80;

        cr0 = (cr0 | CR0_MP | CR0_NE) & ~(CR0_EM | CR0_TS);
        cr4 |= CR4_OSFXSR | CR4_OSXMMEXCPT;
        write_cr0(cr0);
        write_cr4(cr4);
        __asm__ volatile("fninit");
        __asm__ volatile("ldmxcsr %0" : : "m"(mxcsr));
    }

    return cpu_sse_state_enabled() || !CAELUM_REQUIRE_I3_FEATURES;
}

uint32_t cpu_get_features(void) {
    uint32_t features = 0;
    if (cpuid_available) features |= CPU_FEATURE_CPUID;
    if (fpu_available) features |= CPU_FEATURE_FPU;
    if (cx8_available) features |= CPU_FEATURE_CX8;
    if (cmov_available) features |= CPU_FEATURE_CMOV;
    if (fxsr_available) features |= CPU_FEATURE_FXSR;
    if (sse_available) features |= CPU_FEATURE_SSE;
    if (sse2_available) features |= CPU_FEATURE_SSE2;
    if ((feature_ecx & CPUID_SSE3) != 0) features |= CPU_FEATURE_SSE3;
    if ((feature_ecx & CPUID_SSSE3) != 0) features |= CPU_FEATURE_SSSE3;
    if ((feature_ecx & CPUID_SSE41) != 0) features |= CPU_FEATURE_SSE41;
    if ((feature_ecx & CPUID_SSE42) != 0) features |= CPU_FEATURE_SSE42;
    if (cpu_sse_state_enabled()) features |= CPU_FEATURE_OS_SSE;
    return features;
}

int cpu_sse_state_enabled(void) {
    uint32_t cr0;
    if (!fpu_available || !sse_available || !fxsr_available) {
        return 0;
    }
    cr0 = read_cr0();
    return (cr0 & (CR0_MP | CR0_NE | CR0_EM | CR0_TS))
            == (CR0_MP | CR0_NE)
        && (read_cr4() & (CR4_OSFXSR | CR4_OSXMMEXCPT))
            == (CR4_OSFXSR | CR4_OSXMMEXCPT);
}

int cpu_feature_detection_valid(void) {
    if (!cpuid_available) {
        return !CAELUM_REQUIRE_I3_FEATURES;
    }
    return (!sse2_available || sse_available)
        && (!sse_available || (fpu_available && fxsr_available));
}

int cpu_sse_instruction_test(void) {
    extern int cpu_sse_probe_asm(void);
    return cpu_sse_probe_asm();
}

int cpu_sse2_instruction_test(void) {
    extern int cpu_sse2_probe_asm(void);
    return cpu_sse2_probe_asm();
}

int cpu_fpu_state_test(void) {
    extern int cpu_fpu_state_probe_asm(void);
    return cpu_fpu_state_probe_asm();
}
