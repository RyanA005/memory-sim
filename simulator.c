#include "memory.h"

#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void simulator_init(sim_t *sim) {
    memset(sim, 0, sizeof(*sim));

    for (uint32_t address = 0;
         address < PHYSICAL_MEMORY_SIZE;
         address++) {
        sim->ram.bytes[address] = (uint8_t)address;
    }

    uint32_t resident_pages = NUM_VIRTUAL_PAGES;
    if (resident_pages > NUM_PHYSICAL_FRAMES) {
        resident_pages = NUM_PHYSICAL_FRAMES;
    }

    for (uint32_t vpn = 0; vpn < resident_pages; vpn++) {
        sim->page_table.entries[vpn].present = 1;
        sim->page_table.entries[vpn].frame_number = vpn;
    }
}

void print_simulator(const sim_t *sim) {
    printf("\n========================================\n");
    printf("        SIMULATOR CURRENT STATE\n");
    printf("========================================\n");

    print_tlb(&sim->tlb);
    print_page_table(&sim->page_table);
    print_cache(&sim->cache);
    print_ram(&sim->ram);

    printf("\n========================================\n");
}

uint32_t get_hex(uint8_t bits) {
    uint32_t a = 0u;
    if (scanf("%x", &a) != 1u) {
        printf("failed to get hex input\n");
        exit(1u);
    }
    if (a != (a & bit_mask(bits))) {
        a &= bit_mask(bits);
        printf("masking to 0x%x\n", a);
    }
    return a;
}

int get_input(char *buffer, size_t size) {
    printf("> ");
    if (fgets(buffer, (int)size, stdin) == NULL) {
        return 0;
    }

    size_t len = strlen(buffer);
    if (len > 0u && buffer[len - 1u] == '\n') {
        buffer[len - 1u] = '\0';
    }

    if (strcmp(buffer, "quit") == 0 || strcmp(buffer, "exit") == 0) {
        return 0;
    }

    return 1;
}
