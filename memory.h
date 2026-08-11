#ifndef MEMORY_H
#define MEMORY_H

#include <stddef.h>
#include <stdint.h>

/* virtual addresses */
#define VIRTUAL_ADDRESS_BITS 8u
#define VIRTUAL_MEMORY_SIZE (1u << VIRTUAL_ADDRESS_BITS)

/* pages */
#define PAGE_SIZE 16u
#define PAGE_OFFSET_BITS 4u
#define VPN_BITS (VIRTUAL_ADDRESS_BITS - PAGE_OFFSET_BITS)
#define NUM_VIRTUAL_PAGES (VIRTUAL_MEMORY_SIZE / PAGE_SIZE)

/* physical memory */
#define PHYSICAL_MEMORY_SIZE 32u
#define PHYSICAL_ADDRESS_BITS 6u
#define NUM_PHYSICAL_FRAMES (PHYSICAL_MEMORY_SIZE / PAGE_SIZE)

/* cpu cache */
#define CACHE_SIZE 32u
#define BLOCK_SIZE 4u
#define ASSOCIATIVITY 2u
#define ADDRESS_SIZE 8u

#define NUM_CACHE_LINES (CACHE_SIZE / BLOCK_SIZE)
#define NUM_CACHE_SETS (NUM_CACHE_LINES / ASSOCIATIVITY)

#define BLOCK_OFFSET_BITS 2u
#define CACHE_INDEX_BITS 2u
#define CACHE_TAG_BITS (PHYSICAL_ADDRESS_BITS - CACHE_INDEX_BITS - BLOCK_OFFSET_BITS)

/* tlb */
#define TLB_ENTRIES 4u

typedef struct {
    uint32_t tag;
    uint8_t valid;
    uint8_t dirty;
    uint8_t bytes[BLOCK_SIZE];
} cache_line;

typedef struct {
    uint32_t frame_number;
    uint32_t vpn;
    uint8_t valid;
} tlb_entry;

typedef struct {
    uint32_t frame_number;
    uint8_t present;
} page_table_entry;

typedef struct {
    uint32_t accesses;
    uint32_t hits;
    uint32_t misses;
    uint32_t evictions;
} tlb_stats;

typedef struct {
    uint32_t accesses;
    uint32_t page_faults;
} page_table_stats;

typedef struct {
    uint32_t accesses;
    uint32_t hits;
    uint32_t misses;
    uint32_t evictions;
    uint32_t writebacks;
} cache_stats;

typedef struct {
    tlb_entry entries[TLB_ENTRIES];
    tlb_stats stats;
} tlb_t;

typedef struct {
    page_table_entry entries[NUM_VIRTUAL_PAGES];
    page_table_stats stats;
} page_table_t;

typedef struct {
    cache_line lines[NUM_CACHE_SETS][ASSOCIATIVITY];
    cache_stats stats;
    uint32_t clock;
} cache_t;

typedef struct {
    uint8_t bytes[PHYSICAL_MEMORY_SIZE];
} ram_t;

typedef struct {
    tlb_t tlb;
    page_table_t page_table;
    cache_t cache;
    ram_t ram;
} sim_t;

static inline uint32_t log_2(uint32_t x) {
    uint32_t res = 0u;
    while (x >>= 1u) {
        res++;
    }
    return res;
}

static inline uint32_t pow_2(uint32_t x) {
    return (1u << x);
}

static inline uint32_t bit_mask(uint32_t x) {
    return (pow_2(x) - 1u);
}

static inline double hit_rate(uint32_t hits, uint32_t accesses) {
    if (accesses == 0) {
        return 0.0;
    }
    return 100.0 * (double)hits / (double)accesses;
}

void simulator_init(sim_t *sim);
void print_simulator(const sim_t *sim);

int32_t tlb_lookup(sim_t *sim, uint32_t *address);
void print_tlb(const tlb_t *tlb);

int32_t page_table_lookup(sim_t *sim, uint32_t *address);
void print_page_table(const page_table_t *page_table);

int32_t cache_lookup(sim_t *sim, uint32_t *address);
void print_cache(const cache_t *cache);

int32_t ram_lookup(sim_t *sim, uint32_t *address);
void print_ram(const ram_t *ram);

uint32_t get_hex(uint8_t bits);
int get_input(char *buffer, size_t size);

#endif /* MEMORY_H */
