#include <stdio.h>
#include <stddef.h>

#include "../kernel/gdt.c"

void gdt_flush(uint32_t address) {
    (void)address;
}

static int expect_rejected(const char *name, struct gdt_entry *entry, size_t offset, uint8_t mask) {
    struct gdt_entry original = *entry;
    ((uint8_t *)entry)[offset] ^= mask;
    int rejected = !gdt_descriptors_valid();
    *entry = original;
    if (!rejected) {
        fprintf(stderr, "GDT validation accepted malformed %s descriptor\n", name);
        return 0;
    }
    return 1;
}

int main(void) {
    gdt_init();
    if (!gdt_descriptors_valid()) {
        fprintf(stderr, "GDT validation rejected the initialized table\n");
        return 1;
    }

    gdt[1].access |= 0x01U;
    if (!gdt_descriptors_valid()) {
        fprintf(stderr, "GDT validation rejected the hardware accessed bit\n");
        return 1;
    }
    gdt[1].access &= (uint8_t)~0x01U;

    if (!expect_rejected("code base low", &gdt[1], offsetof(struct gdt_entry, base_low), 0x01U)
        || !expect_rejected("code base middle", &gdt[1], offsetof(struct gdt_entry, base_middle), 0x01U)
        || !expect_rejected("code base high", &gdt[1], offsetof(struct gdt_entry, base_high), 0x01U)
        || !expect_rejected("code limit", &gdt[1], offsetof(struct gdt_entry, limit_low), 0x01U)
        || !expect_rejected("code access", &gdt[1], offsetof(struct gdt_entry, access), 0x04U)
        || !expect_rejected("code encoded limit", &gdt[1], offsetof(struct gdt_entry, granularity), 0x01U)
        || !expect_rejected("code granularity flag", &gdt[1], offsetof(struct gdt_entry, granularity), 0x80U)
        || !expect_rejected("code size flag", &gdt[1], offsetof(struct gdt_entry, granularity), 0x40U)
        || !expect_rejected("user data base", &gdt[4], offsetof(struct gdt_entry, base_high), 0x01U)
        || !expect_rejected("null", &gdt[0], offsetof(struct gdt_entry, access), 0x80U)) {
        return 1;
    }

    puts("GDT|PASS|descriptor_validation");
    return 0;
}
