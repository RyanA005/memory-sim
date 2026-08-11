#include "memory.h"

#include <inttypes.h>
#include <stdio.h>

int32_t tlb_lookup(sim_t *sim, uint32_t *address) {
    // virtual = [vpn|offset]
    tlb_t *tlb = &sim->tlb;
    uint32_t virtual = *address;
    uint32_t vpn = virtual >> PAGE_OFFSET_BITS;
    uint32_t offset = virtual & bit_mask(PAGE_OFFSET_BITS);
    uint32_t frame_number = 0;

    printf("from 0x%x, vpn = 0x%x, offset = 0x%x\n", virtual, vpn, offset);
    tlb->stats.accesses++;

    for (uint32_t i = 0; i < TLB_ENTRIES; i++) {
        if (tlb->entries[i].valid && tlb->entries[i].vpn == vpn) {
            tlb->stats.hits++;
            frame_number = tlb->entries[i].frame_number;
            printf("valid, frame number = 0x%x\n", frame_number);
            *address = (frame_number << PAGE_OFFSET_BITS) | offset;
            return 0;
        }
    }

    printf("tlb miss\n");
    tlb->stats.misses++;
    return -1;
}

void print_tlb(const tlb_t *tlb) {
    printf("\n=== TLB ===\n");
    printf("entry | valid | VPN      | frame\n");
    printf("------+-------+----------+----------\n");

    for (uint32_t i = 0; i < TLB_ENTRIES; i++) {
        const tlb_entry *entry = &tlb->entries[i];

        printf("%5" PRIu32 " | %5u | ", i, entry->valid);

        if (entry->valid) {
            printf("0x%06" PRIx32 " | 0x%06" PRIx32 "\n",
                   entry->vpn,
                   entry->frame_number);
        } else {
            printf("       -- |         --\n");
        }
    }

    printf("\nTLB statistics:\n");
    printf("  accesses:  %" PRIu32 "\n", tlb->stats.accesses);
    printf("  hits:      %" PRIu32 "\n", tlb->stats.hits);
    printf("  misses:    %" PRIu32 "\n", tlb->stats.misses);
    printf("  evictions: %" PRIu32 "\n", tlb->stats.evictions);
    printf("  hit rate:  %.2f%%\n",
           hit_rate(tlb->stats.hits, tlb->stats.accesses));
}

int32_t page_table_lookup(sim_t *sim, uint32_t *address) {
    tlb_t *tlb = &sim->tlb;
    page_table_t *page_table = &sim->page_table;
    uint32_t virtual = *address;
    uint32_t vpn = virtual >> PAGE_OFFSET_BITS;
    uint32_t offset = virtual & bit_mask(PAGE_OFFSET_BITS);
    uint32_t frame_number = 0;

    page_table->stats.accesses++;
    page_table_entry *entry = &page_table->entries[vpn];

    if (!entry->present) {
        page_table->stats.page_faults++;
        printf("page fault\n");
        return -1;
    }

    frame_number = entry->frame_number;
    for (uint32_t i = 0; i < TLB_ENTRIES; i++) {
        if (!tlb->entries[i].valid) {
            printf("inserting at frame number 0x%x\n", frame_number);
            tlb->entries[i].valid = 1;
            tlb->entries[i].vpn = vpn;
            tlb->entries[i].frame_number = frame_number;
            break;
        }
    }

    *address = (frame_number << PAGE_OFFSET_BITS) | offset;
    printf("physical address: 0x%x\n", *address);
    return 0;
}

void print_page_table(const page_table_t *page_table) {
    printf("\n=== PAGE TABLE ===\n");
    printf("VPN      | present | frame\n");
    printf("---------+---------+----------\n");

    for (uint32_t vpn = 0; vpn < NUM_VIRTUAL_PAGES; vpn++) {
        const page_table_entry *entry = &page_table->entries[vpn];

        printf("0x%06" PRIx32 " | %7u | ", vpn, entry->present);

        if (entry->present) {
            printf("0x%06" PRIx32 "\n", entry->frame_number);
        } else {
            printf("        --\n");
        }
    }

    printf("\nPage-table statistics:\n");
    printf("  accesses:    %" PRIu32 "\n", page_table->stats.accesses);
    printf("  page faults: %" PRIu32 "\n", page_table->stats.page_faults);
}
