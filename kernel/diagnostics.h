#ifndef CAELUM_DIAGNOSTICS_H
#define CAELUM_DIAGNOSTICS_H

#include <stdint.h>

void diagnostics_start(void);
void diagnostics_init_start(const char* id);
void diagnostics_cpu_features(uint32_t features);
int diagnostics_init_result(const char* id, int passed, uint32_t failure_code);
void diagnostics_group_start(const char* id);
void diagnostics_group_finish(const char* id);
void diagnostics_test_result(const char* id, int passed, uint32_t failure_code);
void diagnostics_test_skip(const char* id, const char* reason);
void diagnostics_exception(uint32_t vector, uint32_t eip, uint32_t error_code)
    __attribute__((noreturn));
void diagnostics_unexpected_irq(uint32_t vector) __attribute__((noreturn));
void diagnostics_finish(void) __attribute__((noreturn));

#endif
