#include "heap.h"
#include "diagnostics.h"

void heap_test(void) {
    uint32_t used_before = heap_get_used();
    void* p1 = kmalloc(64);
    void* p2 = kmalloc(128);
    diagnostics_test_result("mem.heap.alloc_nonzero", p1 != 0 && p2 != 0, 1);
    diagnostics_test_result(
        "mem.heap.allocations_nonoverlap",
        p1 != 0 && p2 != 0
            && ((uintptr_t)p1 + 64U <= (uintptr_t)p2
                || (uintptr_t)p2 + 128U <= (uintptr_t)p1),
        1
    );

    kfree(p1);
    void* p3 = kmalloc(64);
    diagnostics_test_result("mem.heap.free_block_reused", p1 != 0 && p3 == p1, 1);
    kfree(p3);
    kfree(p2);

    diagnostics_test_result("mem.heap.zero_size_rejected", kmalloc(0) == 0, 1);

    void* p5 = kmalloc(32);
    if (p5 != 0) {
        ((uint8_t*)p5)[0] = 0xA5;
    }
    void* p6 = krealloc(p5, 128);
    diagnostics_test_result(
        "mem.heap.realloc_preserves_data",
        p5 != 0 && p6 != 0 && ((uint8_t*)p6)[0] == 0xA5,
        1
    );
    if (p6 != 0) {
        kfree(p6);
    } else {
        kfree(p5);
    }

    void* p7 = krealloc((void*)0, 48);
    diagnostics_test_result("mem.heap.realloc_null_allocates", p7 != 0, 1);
    kfree(p7);

    kfree((void*)0);
    diagnostics_test_result(
        "mem.heap.allocations_released",
        heap_get_used() == used_before,
        1
    );
}
