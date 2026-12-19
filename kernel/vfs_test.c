#include "vfs.h"
#include "diagnostics.h"

#include <stddef.h>

void vfs_test(void) {
    static const char name[] = "diagnostic";
    static const char expected[] = "read-write-check";
    static uint8_t oversized[513] = {0};
    uint8_t actual[sizeof(expected)] = {0};

    int32_t created = rust_vfs_create(name, sizeof(name) - 1U, VFS_TYPE_REGULAR);
    diagnostics_test_result("vfs.create", created == 0, 1);
    if (created != 0) {
        diagnostics_test_result("vfs.write", 0, 1);
        diagnostics_test_result("vfs.read", 0, 1);
        diagnostics_test_result("vfs.data_matches", 0, 1);
        diagnostics_test_result("vfs.duplicate_rejected", 0, 1);
        diagnostics_test_result("vfs.write_limit_rejected", 0, 1);
        return;
    }

    int32_t written = rust_vfs_write(
        name, sizeof(name) - 1U, expected, sizeof(expected) - 1U
    );
    diagnostics_test_result(
        "vfs.write",
        written == (int32_t)(sizeof(expected) - 1U),
        1
    );

    int32_t read = rust_vfs_read(
        name, sizeof(name) - 1U, actual, sizeof(actual)
    );
    int32_t oversized_read = rust_vfs_read(
        name, sizeof(name) - 1U, oversized, sizeof(oversized)
    );
    diagnostics_test_result(
        "vfs.read",
        read == (int32_t)(sizeof(expected) - 1U) && oversized_read == -1,
        1
    );

    int matches = read == (int32_t)(sizeof(expected) - 1U);
    for (size_t i = 0; matches && i < sizeof(expected) - 1U; i++) {
        matches = actual[i] == (uint8_t)expected[i];
    }
    diagnostics_test_result("vfs.data_matches", matches, 1);
    diagnostics_test_result(
        "vfs.duplicate_rejected",
        rust_vfs_create(name, sizeof(name) - 1U, VFS_TYPE_REGULAR) != 0,
        1
    );
    diagnostics_test_result(
        "vfs.write_limit_rejected",
        rust_vfs_write(name, sizeof(name) - 1U, (const char*)oversized, sizeof(oversized)) != 0,
        1
    );
}