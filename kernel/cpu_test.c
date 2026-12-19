#include "cpu.h"
#include "diagnostics.h"

void cpu_tests(void) {
    int feature_detection_passed = cpu_feature_detection_valid();
    uint32_t features = cpu_get_features();

    diagnostics_test_result(
        "arch.cpu.feature_detection",
        feature_detection_passed,
        1
    );
    if ((features & CPU_FEATURE_SSE) != 0) {
        int sse_enabled = cpu_sse_state_enabled();
        diagnostics_test_result(
            "arch.cpu.sse_init",
            sse_enabled && cpu_sse_instruction_test(),
            1
        );
        diagnostics_test_result(
            "arch.cpu.fpu_mxcsr_state",
            sse_enabled && cpu_fpu_state_test(),
            1
        );
    } else {
        diagnostics_test_skip("arch.cpu.sse_init", "CPUID_SSE_unavailable");
        diagnostics_test_skip(
            "arch.cpu.fpu_mxcsr_state",
            "CPUID_SSE_unavailable"
        );
    }
    if ((features & CPU_FEATURE_SSE2) != 0) {
        diagnostics_test_result(
            "arch.cpu.sse2_instruction",
            cpu_sse_state_enabled() && cpu_sse2_instruction_test(),
            1
        );
    } else {
        diagnostics_test_skip(
            "arch.cpu.sse2_instruction",
            "CPUID_SSE2_unavailable"
        );
    }
}
