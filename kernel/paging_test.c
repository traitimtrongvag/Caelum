#include "paging.h"
#include "diagnostics.h"

void paging_test(void) {
    page_directory_t* dir = paging_get_current_directory();
    diagnostics_test_result("mem.paging.directory_active", dir != 0, 1);

    uint32_t vaddr = 0x02000000;
    uint32_t paddr = 0x01000000;
    int map_result = paging_map_page(vaddr, paddr, PAGE_PRESENT | PAGE_WRITE);
    uint32_t resolved = paging_get_physical_address(vaddr);
    diagnostics_test_result(
        "mem.paging.map_translation",
        map_result == 0 && resolved == paddr,
        1
    );
    if (map_result == 0 && resolved == paddr) {
        volatile uint32_t* mapped = (volatile uint32_t*)vaddr;
        uint32_t saved = *mapped;
        *mapped = 0xCA31A55AU;
        diagnostics_test_result("mem.paging.mapped_read_write", *mapped == 0xCA31A55AU, 1);
        *mapped = saved;
    } else {
        diagnostics_test_result("mem.paging.mapped_read_write", 0, 1);
    }
    diagnostics_test_result(
        "mem.paging.offset_preserved",
        paging_get_physical_address(vaddr + 0x123U) == paddr + 0x123U,
        1
    );
    diagnostics_test_result(
        "mem.paging.unaligned_map_rejected",
        paging_map_page(vaddr + 1U, paddr, PAGE_PRESENT | PAGE_WRITE) != 0,
        1
    );
    diagnostics_test_result("mem.paging.unmap", paging_unmap_page(vaddr) == 0, 1);
    uint32_t after_unmap = paging_get_physical_address(vaddr);
    diagnostics_test_result("mem.paging.unmapped_absent", after_unmap == 0, 1);

    uint32_t unmapped_vaddr = 0x80000000;
    uint32_t result = paging_get_physical_address(unmapped_vaddr);
    diagnostics_test_result("mem.paging.unmapped_high_absent", result == 0, 1);
}
