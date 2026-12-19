#ifndef CAELUM_CPU_H
#define CAELUM_CPU_H

#include <stdint.h>

#define CPU_FEATURE_CPUID  (1U << 0)
#define CPU_FEATURE_FXSR   (1U << 1)
#define CPU_FEATURE_SSE    (1U << 2)
#define CPU_FEATURE_SSE2   (1U << 3)
#define CPU_FEATURE_SSE3   (1U << 4)
#define CPU_FEATURE_SSSE3  (1U << 5)
#define CPU_FEATURE_SSE41  (1U << 6)
#define CPU_FEATURE_SSE42  (1U << 7)
#define CPU_FEATURE_OS_SSE (1U << 8)
#define CPU_FEATURE_FPU   (1U << 9)
#define CPU_FEATURE_CX8   (1U << 10)
#define CPU_FEATURE_CMOV  (1U << 11)

int cpu_initialize(void);
uint32_t cpu_get_features(void);
int cpu_feature_detection_valid(void);
int cpu_sse_state_enabled(void);
int cpu_sse_instruction_test(void);
int cpu_sse2_instruction_test(void);
int cpu_fpu_state_test(void);

#endif
