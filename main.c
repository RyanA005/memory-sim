#include "memory.h"

#include "mmu.c"
#include "cache.c"
#include "simulator.c"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void) {

    sim_t sim;
    simulator_init(&sim);

    char buffer[32];

    printf("commands: <hex addr>, tlb, pt, cache, ram, all, quit\n");

    while (get_input(buffer, sizeof(buffer))) {

        if (strcmp(buffer, "tlb") == 0) {
            print_tlb(&sim.tlb);
            continue;
        }
        if (strcmp(buffer, "pt") == 0) {
            print_page_table(&sim.page_table);
            continue;
        }
        if (strcmp(buffer, "cache") == 0) {
            print_cache(&sim.cache);
            continue;
        }
        if (strcmp(buffer, "ram") == 0) {
            print_ram(&sim.ram);
            continue;
        }
        if (strcmp(buffer, "all") == 0) {
            print_simulator(&sim);
            continue;
        }

        char *end = NULL;
        uint32_t address = (uint32_t)strtoul(buffer, &end, 16);
        if (end == buffer || *end != '\0') {
            printf("unknown command: %s\n", buffer);
            continue;
        }
        if (address != (address & bit_mask(VIRTUAL_ADDRESS_BITS))) {
            address &= bit_mask(VIRTUAL_ADDRESS_BITS);
            printf("masking to 0x%x\n", address);
        }

        if (tlb_lookup(&sim, &address) < 0) {
            if (page_table_lookup(&sim, &address) < 0) {
                continue;
            }
        }
        if (cache_lookup(&sim, &address) < 0) {
            if (ram_lookup(&sim, &address) < 0) {
                continue;
            }
        }
    }

    return 0;
}
