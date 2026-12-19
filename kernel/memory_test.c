#include <stdint.h>
#include "diagnostics.h"

#define PAGE_POOL_START 0x00800000U
#define PAGE_POOL_END   0x00C00000U
#define PAGE_SIZE       4096U

extern uint32_t rust_allocate_page(void);
extern void rust_free_page(uint32_t page);
extern uint32_t rust_get_free_memory(void);

void memory_test(void) {
    uint32_t free_before = rust_get_free_memory();
    uint32_t page = rust_allocate_page();
    int valid_page = page >= PAGE_POOL_START
        && page < PAGE_POOL_END
        && (page & (PAGE_SIZE - 1U)) == 0;

    diagnostics_test_result("mem.page.allocate_valid", valid_page, 1);

    if (valid_page) {
        volatile uint32_t* words = (volatile uint32_t*)page;
        words[0] = 0xCA31A55AU;
        words[(PAGE_SIZE / sizeof(uint32_t)) - 1U] = 0x5AA531ACU;
        diagnostics_test_result(
            "mem.page.read_write",
            words[0] == 0xCA31A55AU
                && words[(PAGE_SIZE / sizeof(uint32_t)) - 1U] == 0x5AA531ACU,
            1
        );
        words[0] = 0;
        words[(PAGE_SIZE / sizeof(uint32_t)) - 1U] = 0;
        rust_free_page(page);
        uint32_t free_after_first = rust_get_free_memory();
        rust_free_page(page);
        diagnostics_test_result(
            "mem.page.double_free_ignored",
            rust_get_free_memory() == free_after_first,
            1
        );

        uint32_t reused = rust_allocate_page();
        uint32_t second = rust_allocate_page();
        diagnostics_test_result(
            "mem.page.reuse_unique",
            reused == page && second != 0 && second != reused,
            1
        );
        rust_free_page(reused);
        rust_free_page(second);
        diagnostics_test_result(
            "mem.page.free_restores_count",
            rust_get_free_memory() == free_before,
            1
        );
    } else {
        diagnostics_test_result("mem.page.read_write", 0, 1);
        diagnostics_test_result("mem.page.double_free_ignored", 0, 1);
        diagnostics_test_result("mem.page.reuse_unique", 0, 1);
        diagnostics_test_result("mem.page.free_restores_count", 0, 1);
    }
}
