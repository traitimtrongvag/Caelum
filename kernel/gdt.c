#include "gdt.h"

struct gdt_entry {
    uint16_t limit_low;
    uint16_t base_low;
    uint8_t base_middle;
    uint8_t access;
    uint8_t granularity;
    uint8_t base_high;
} __attribute__((packed));

struct gdt_ptr {
    uint16_t limit;
    uint32_t base;
} __attribute__((packed));

struct gdt_entry gdt[GDT_ENTRIES];
struct gdt_ptr gdtp;

extern void gdt_flush(uint32_t);

void gdt_set_gate(int num, uint32_t base, uint32_t limit, uint8_t access, uint8_t gran) {
    gdt[num].base_low = (base & 0xFFFF);
    gdt[num].base_middle = (base >> 16) & 0xFF;
    gdt[num].base_high = (base >> 24) & 0xFF;
    gdt[num].limit_low = (limit & 0xFFFF);
    gdt[num].granularity = ((limit >> 16) & 0x0F) | (gran & 0xF0);
    gdt[num].access = access;
}

void gdt_init(void) {
    gdtp.limit = (sizeof(struct gdt_entry) * GDT_ENTRIES) - 1;
    gdtp.base = (uint32_t)&gdt;
    
    gdt_set_gate(0, 0, 0, 0, 0);
    gdt_set_gate(1, 0, 0xFFFFFFFF, 0x9A, 0xCF);
    gdt_set_gate(2, 0, 0xFFFFFFFF, 0x92, 0xCF);
    gdt_set_gate(3, 0, 0xFFFFFFFF, 0xFA, 0xCF);
    gdt_set_gate(4, 0, 0xFFFFFFFF, 0xF2, 0xCF);
    
    gdt_flush((uint32_t)&gdtp);
}

void gdt_install(void) {
    gdt_init();
}

int gdt_is_active(void) {
    struct gdt_ptr active;
    __asm__ volatile("sgdt %0" : "=m"(active));
    return active.base == (uint32_t)&gdt && active.limit == gdtp.limit;
}

static uint32_t gdt_entry_base(const struct gdt_entry *entry) {
    return ((uint32_t)entry->base_high << 24)
        | ((uint32_t)entry->base_middle << 16)
        | entry->base_low;
}

static uint32_t gdt_entry_effective_limit(const struct gdt_entry *entry) {
    uint32_t limit = ((uint32_t)(entry->granularity & 0x0FU) << 16)
        | entry->limit_low;
    if ((entry->granularity & 0x80U) != 0) {
        limit = (limit << 12) | 0xFFFU;
    }
    return limit;
}

static int gdt_entry_is_flat_32bit(const struct gdt_entry *entry, uint8_t access) {
    /* The processor may set the accessed bit when loading a selector. */
    return gdt_entry_base(entry) == 0
        && gdt_entry_effective_limit(entry) == UINT32_MAX
        && (entry->access & 0xFEU) == access
        && (entry->granularity & 0xF0U) == GDT_GRANULARITY_4K;
}

int gdt_descriptors_valid(void) {
    return gdt_entry_base(&gdt[0]) == 0
        && gdt[0].limit_low == 0
        && gdt[0].access == 0
        && gdt[0].granularity == 0
        && gdt_entry_is_flat_32bit(&gdt[1], 0x9AU)
        && gdt_entry_is_flat_32bit(&gdt[2], 0x92U)
        && gdt_entry_is_flat_32bit(&gdt[3], 0xFAU)
        && gdt_entry_is_flat_32bit(&gdt[4], 0xF2U);
}

