#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include "log.h"

#define VA_BITS        12
#define PAGE_SIZE      8
#define OFFSET_BITS    3
#define VPN_BITS       (VA_BITS - OFFSET_BITS)

#define LEVEL_BITS     3
#define LEVEL_ENTRIES  (1 << LEVEL_BITS)

#define PHYS_MEM_SIZE  1024
#define NUM_FRAMES     (PHYS_MEM_SIZE / PAGE_SIZE)

#define TLB_SIZE       16

#define FRAME_BITMASK0 0
#define FRAME_BITMASK1 1
#define FRAME_ROOT_PD1 2

typedef struct {
    uint8_t pfn     : 7;
    uint8_t present : 1;
} PTE;

typedef struct {
    bool     valid;
    uint16_t vpn;
    uint16_t pfn;
    uint64_t last_used;
} TLBEntry;

typedef enum {
    POLICY_RR,
    POLICY_LRU
} Policy;

static PTE     root_pd1[LEVEL_ENTRIES];
static PTE    *pd2_tables[NUM_FRAMES];
static PTE    *pt_tables[NUM_FRAMES];

static bool     frame_used[NUM_FRAMES];
static int16_t  frame_vpn[NUM_FRAMES];
static uint64_t frame_last_used[NUM_FRAMES];

static uint64_t frame_bitmask[2];

static TLBEntry tlb[TLB_SIZE];
static int tlb_rr_index = 0;
static int swap_rr_index = 0;

static uint64_t global_time = 0;
static Policy current_policy = POLICY_RR;

static inline uint16_t get_offset(uint16_t va) {
    return va & ((1u << OFFSET_BITS) - 1u);
}

static inline uint16_t get_vpn(uint16_t va) {
    return va >> OFFSET_BITS;
}

static inline void split_vpn(uint16_t vpn, uint16_t *l1, uint16_t *l2, uint16_t *l3) {
    *l3 = vpn & ((1u << LEVEL_BITS) - 1u);
    *l2 = (vpn >> LEVEL_BITS) & ((1u << LEVEL_BITS) - 1u);
    *l1 = (vpn >> (2 * LEVEL_BITS)) & ((1u << LEVEL_BITS) - 1u);
}

static inline void set_frame_swappable(int f, bool swappable) {
    int idx = f / 64;
    int bit = f % 64;
    if (swappable)
        frame_bitmask[idx] |= (1ull << bit);
    else
        frame_bitmask[idx] &= ~(1ull << bit);
}

static inline bool is_frame_swappable(int f) {
    int idx = f / 64;
    int bit = f % 64;
    return (frame_bitmask[idx] >> bit) & 1ull;
}

static void reserve_frame(int f, bool swappable) {
    frame_used[f]      = true;
    frame_vpn[f]       = -1;
    frame_last_used[f] = 0;
    set_frame_swappable(f, swappable);
}

static void clear_page_table_entry(uint16_t vpn);
static int  alloc_frame_for_page_table(void);
static int  alloc_frame_for_data_page(void);

static int tlb_lookup_index(uint16_t vpn) {
    for (int i = 0; i < TLB_SIZE; i++) {
        if (tlb[i].valid && tlb[i].vpn == vpn)
            return i;
    }
    return -1;
}

static uint16_t tlb_lookup(uint16_t vpn, bool *hit) {
    int idx = tlb_lookup_index(vpn);
    if (idx >= 0) {
        *hit = true;
        if (current_policy == POLICY_LRU)
            tlb[idx].last_used = ++global_time;
        return tlb[idx].pfn;
    }
    *hit = false;
    return 0;
}

static void tlb_invalidate_vpn(uint16_t vpn) {
    for (int i = 0; i < TLB_SIZE; i++)
        if (tlb[i].valid && tlb[i].vpn == vpn)
            tlb[i].valid = false;
}

static void tlb_update(uint16_t vpn, uint16_t pfn) {
    int idx = 0;

    if (current_policy == POLICY_RR) {
        idx = tlb_rr_index;
        tlb_rr_index = (tlb_rr_index + 1) % TLB_SIZE;
    } else {
        int empty = -1;
        for (int i = 0; i < TLB_SIZE; i++)
            if (!tlb[i].valid) { empty = i; break; }

        if (empty >= 0)
            idx = empty;
        else {
            uint64_t best = tlb[0].last_used;
            idx = 0;
            for (int i = 1; i < TLB_SIZE; i++)
                if (tlb[i].last_used < best) {
                    best = tlb[i].last_used;
                    idx = i;
                }
        }
    }

    tlb[idx].valid     = true;
    tlb[idx].vpn       = vpn;
    tlb[idx].pfn       = pfn;
    tlb[idx].last_used = ++global_time;
}

static PTE *get_pd2(uint16_t idx1) {
    PTE *e = &root_pd1[idx1];
    if (!e->present) {
        int f = alloc_frame_for_page_table();
        e->present = 1;
        e->pfn = (uint8_t)f;

        pd2_tables[f] = calloc(LEVEL_ENTRIES, sizeof(PTE));
        if (!pd2_tables[f]) exit(1);
    }
    return pd2_tables[e->pfn];
}

static PTE *get_pt(uint16_t idx1, uint16_t idx2) {
    PTE *pd2 = get_pd2(idx1);
    PTE *e = &pd2[idx2];

    if (!e->present) {
        int f = alloc_frame_for_page_table();
        e->present = 1;
        e->pfn = (uint8_t)f;

        pt_tables[f] = calloc(LEVEL_ENTRIES, sizeof(PTE));
        if (!pt_tables[f]) exit(1);
    }
    return pt_tables[e->pfn];
}

static uint16_t page_table_lookup(uint16_t vpn, bool *hit) {
    uint16_t l1, l2, l3;
    split_vpn(vpn, &l1, &l2, &l3);

    PTE e1 = root_pd1[l1];
    if (!e1.present) { *hit = false; return 0; }

    PTE *pd2 = pd2_tables[e1.pfn];
    PTE e2 = pd2[l2];
    if (!e2.present) { *hit = false; return 0; }

    PTE *pt = pt_tables[e2.pfn];
    PTE e3 = pt[l3];
    if (!e3.present) { *hit = false; return 0; }

    *hit = true;
    return e3.pfn;
}

static void page_table_set(uint16_t vpn, uint16_t pfn) {
    uint16_t l1, l2, l3;
    split_vpn(vpn, &l1, &l2, &l3);
    PTE *pt = get_pt(l1, l2);
    pt[l3].present = 1;
    pt[l3].pfn     = (uint8_t)pfn;
}

static void clear_page_table_entry(uint16_t vpn) {
    uint16_t l1, l2, l3;
    split_vpn(vpn, &l1, &l2, &l3);

    PTE e1 = root_pd1[l1];
    if (!e1.present) return;

    PTE *pd2 = pd2_tables[e1.pfn];
    PTE e2 = pd2[l2];
    if (!e2.present) return;

    PTE *pt = pt_tables[e2.pfn];
    pt[l3].present = 0;
    pt[l3].pfn = 0;
}

static int alloc_frame_internal(bool for_page_table) {
    for (int i = 0; i < NUM_FRAMES; i++)
        if (!frame_used[i]) {
            frame_used[i] = true;
            frame_vpn[i] = -1;
            frame_last_used[i] = 0;
            set_frame_swappable(i, !for_page_table);
            return i;
        }

    int victim = -1;

    if (current_policy == POLICY_RR) {
        while (1) {
            int f = swap_rr_index;
            swap_rr_index = (swap_rr_index + 1) % NUM_FRAMES;

            if (!is_frame_swappable(f)) continue;
            if (!frame_used[f]) continue;
            if (frame_vpn[f] < 0) continue;

            victim = f;
            break;
        }
    } else {
        uint64_t best;
        bool init = false;
        for (int f = 0; f < NUM_FRAMES; f++) {
            if (!frame_used[f]) continue;
            if (!is_frame_swappable(f)) continue;
            if (frame_vpn[f] < 0) continue;

            if (!init || frame_last_used[f] < best) {
                best = frame_last_used[f];
                victim = f;
                init = true;
            }
        }
        if (victim < 0) exit(1);
    }

    int16_t victim_vpn = frame_vpn[victim];
    if (victim_vpn >= 0) {
        clear_page_table_entry((uint16_t)victim_vpn);
        tlb_invalidate_vpn((uint16_t)victim_vpn);
    }

    frame_used[victim] = true;
    frame_vpn[victim] = -1;
    frame_last_used[victim] = 0;

    set_frame_swappable(victim, !for_page_table);
    return victim;
}

static int alloc_frame_for_page_table(void) {
    return alloc_frame_internal(true);
}

static int alloc_frame_for_data_page(void) {
    return alloc_frame_internal(false);
}

static void init_simulator(Policy policy) {
    current_policy = policy;
    global_time = 0;
    tlb_rr_index = 0;
    swap_rr_index = 0;

    for (int i = 0; i < NUM_FRAMES; i++) {
        frame_used[i] = false;
        frame_vpn[i] = -1;
        frame_last_used[i] = 0;
        pd2_tables[i] = NULL;
        pt_tables[i] = NULL;
    }

    frame_bitmask[0] = ~0ull;
    frame_bitmask[1] = ~0ull;

    reserve_frame(FRAME_BITMASK0, false);
    reserve_frame(FRAME_BITMASK1, false);
    reserve_frame(FRAME_ROOT_PD1, false);

    for (int i = 0; i < LEVEL_ENTRIES; i++) {
        root_pd1[i].present = 0;
        root_pd1[i].pfn = 0;
    }

    for (int i = 0; i < TLB_SIZE; i++) {
        tlb[i].valid = false;
        tlb[i].vpn = 0;
        tlb[i].pfn = 0;
        tlb[i].last_used = 0;
    }
}

static void simulate_access(uint16_t va) {
    uint16_t offset = get_offset(va);
    uint16_t vpn    = get_vpn(va);

    log_va_access(va);

    bool hit = false;
    uint16_t pfn = tlb_lookup(vpn, &hit);

    if (hit) {
        log_tlb_hit(vpn, pfn);
        uint16_t pa = (pfn << OFFSET_BITS) | offset;
        frame_last_used[pfn] = ++global_time;
        log_pa_result(pa);
        return;
    }

    log_tlb_miss(vpn);

    bool pt_hit = false;
    pfn = page_table_lookup(vpn, &pt_hit);

    if (pt_hit) {
        log_pt_hit(vpn, pfn);
        log_tlb_update(vpn, pfn);
        tlb_update(vpn, pfn);

        log_va_access(va);
        log_tlb_hit(vpn, pfn);

        uint16_t pa = (pfn << OFFSET_BITS) | offset;
        frame_last_used[pfn] = ++global_time;
        log_pa_result(pa);
        return;
    }

    log_pt_miss(vpn);

    int frame = alloc_frame_for_data_page();
    frame_vpn[frame] = vpn;
    frame_last_used[frame] = ++global_time;

    page_table_set(vpn, frame);
    log_pt_update(vpn, frame);

    log_tlb_update(vpn, frame);
    tlb_update(vpn, frame);

    log_va_access(va);
    log_tlb_hit(vpn, frame);

    uint16_t pa = (frame << OFFSET_BITS) | offset;
    log_pa_result(pa);
}

int main(int argc, char *argv[]) {
    char *policy_str = NULL;
    char *input_path = NULL;
    char *log_path   = NULL;

    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "-p") && i + 1 < argc)
            policy_str = argv[++i];
        else if (!strcmp(argv[i], "-f") && i + 1 < argc)
            input_path = argv[++i];
        else if (!strcmp(argv[i], "-l") && i + 1 < argc)
            log_path = argv[++i];
    }

    if (!policy_str || !input_path || !log_path) {
        fprintf(stderr, "Usage: %s -p RR|LRU -f input -l log\n", argv[0]);
        return 1;
    }

    Policy policy;
    if (!strcmp(policy_str, "RR"))
        policy = POLICY_RR;
    else if (!strcmp(policy_str, "LRU"))
        policy = POLICY_LRU;
    else {
        fprintf(stderr, "Unknown policy\n");
        return 1;
    }

    FILE *in = fopen(input_path, "r");
    if (!in) { perror("input"); return 1; }

    open_log_file(log_path);
    init_simulator(policy);

    int n_access = 0;
    if (fscanf(in, "%d", &n_access) != 1) {
        fprintf(stderr, "Invalid access count\n");
        fclose(in);
        close_log_file();
        return 1;
    }

    for (int i = 0; i < n_access; i++) {
        unsigned int va_hex;
        if (fscanf(in, "%x", &va_hex) != 1)
            break;
        simulate_access((uint16_t)(va_hex & 0xFFFu));
    }

    fclose(in);
    close_log_file();
    return 0;
}
