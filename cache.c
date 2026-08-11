#include "memory.h"

#include <inttypes.h>
#include <stdio.h>

int32_t cache_lookup(sim_t *sim, uint32_t *address) {
    // physical address = [tag|index|offset]
    cache_t *cache = &sim->cache;
    uint32_t physical = *address;
    uint32_t tag = (*address) >> (BLOCK_OFFSET_BITS + CACHE_INDEX_BITS);
    uint32_t index = ((*address) >> BLOCK_OFFSET_BITS) & bit_mask(CACHE_INDEX_BITS);
    uint32_t offset = (*address) & bit_mask(BLOCK_OFFSET_BITS);

    printf("from 0x%x, tag = 0x%x, index = 0x%x, offset = 0x%x\n", physical, tag, index, offset);
    cache->stats.accesses++;

    // go to index, search all ways, determine valid + proper tag, return
    for (uint32_t i = 0; i < ASSOCIATIVITY; i++) {
        if (cache->lines[index][i].valid && cache->lines[index][i].tag == tag) {
            printf("cache hit!\n");
            cache->stats.hits++;
            *address = cache->lines[index][i].bytes[offset];
            return 0;
        }
    }

    printf("cache miss\n");
    cache->stats.misses++;
    return -1;
}

void print_cache(const cache_t *cache) {
    printf("\n=== CACHE ===\n");
    printf("set | way | valid | dirty | tag      | bytes\n");
    printf("----+-----+-------+-------+----------+");

    for (uint32_t i = 0; i < BLOCK_SIZE; i++) {
        printf("---");
    }
    printf("\n");

    for (uint32_t set = 0; set < NUM_CACHE_SETS; set++) {
        for (uint32_t way = 0; way < ASSOCIATIVITY; way++) {
            const cache_line *line = &cache->lines[set][way];

            printf("%3" PRIu32 " | %3" PRIu32 " | %5u | %5u | ",
                   set, way, line->valid, line->dirty);

            if (line->valid) {
                printf("0x%06" PRIx32 " | ", line->tag);

                for (uint32_t byte = 0; byte < BLOCK_SIZE; byte++) {
                    printf("%02x ", line->bytes[byte]);
                }
            } else {
                printf("      -- | ");

                for (uint32_t byte = 0; byte < BLOCK_SIZE; byte++) {
                    printf("-- ");
                }
            }

            printf("\n");
        }
    }

    printf("\nCache statistics:\n");
    printf("  accesses:   %" PRIu32 "\n", cache->stats.accesses);
    printf("  hits:       %" PRIu32 "\n", cache->stats.hits);
    printf("  misses:     %" PRIu32 "\n", cache->stats.misses);
    printf("  evictions:  %" PRIu32 "\n", cache->stats.evictions);
    printf("  writebacks: %" PRIu32 "\n", cache->stats.writebacks);
    printf("  hit rate:   %.2f%%\n",
           hit_rate(cache->stats.hits, cache->stats.accesses));
}

int32_t ram_lookup(sim_t *sim, uint32_t *address) {
    // address cooresponds to ram already, just find base and sub it in
    ram_t *ram = &sim->ram;
    cache_t *cache = &sim->cache;
    uint32_t address_base = (*address) - ((*address) & bit_mask(BLOCK_OFFSET_BITS));
    uint32_t tag = (*address) >> (BLOCK_OFFSET_BITS + CACHE_INDEX_BITS);
    uint32_t index = ((*address) >> BLOCK_OFFSET_BITS) & bit_mask(CACHE_INDEX_BITS);
    uint32_t offset = (*address) & bit_mask(BLOCK_OFFSET_BITS);

    cache_line *line = &cache->lines[index][0]; // dumb for now, just replace first

    cache->stats.evictions++;
    for (uint32_t j = 0; j < BLOCK_SIZE; j++) {
        line->bytes[j] = ram->bytes[address_base + j];
    }
    line->valid = 1;
    line->dirty = 0;
    line->tag = tag;
    *address = line->bytes[offset];

    return 0;
}

void print_ram(const ram_t *ram) {
    printf("\n=== RAM ===\n");

    for (uint32_t row = 0; row < PHYSICAL_MEMORY_SIZE; row += PAGE_SIZE) {
        printf("0x%02x:", row);

        for (uint32_t col = 0; col < PAGE_SIZE; col++) {
            printf(" %02x", ram->bytes[row + col]);
        }

        printf("\n");
    }
}
