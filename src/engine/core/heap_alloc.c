/* @orig func_00120E60 0x00120E60 */
#include "ps2types.h"

/**
 * heap_alloc - the game's heap allocator (82 callers). Interrupts stay disabled for the whole call.
 *
 * @param size       bytes wanted; 0 returns NULL
 * @param mode       placement strategy:
 *                     0  heap_sys_alloc (libc malloc backed); if that fails, retry as mode 2
 *                     1  arena, first fit scanning backward, carved from the END of the free range
 *                     2  arena, first fit scanning forward, carved from the START of the free range
 *                     4  arena, best fit scanning backward, carved from the END of the free range
 *                     other values return NULL
 *                   A failed arena mode (1/2/4) falls back to one heap_sys_alloc attempt.
 * @param alignment  power of two; values below 2 mean 16
 *
 * Arena blocks get a two-word header just below the returned pointer: [-8] = block start, [-4] = block size
 * (rounded up to 4, includes the alignment slack); heap_free reads it back. Free space is the list of
 * [start, end) pairs in g_heap_ranges; emptied ranges are squeezed out with util_mem_copy.
 * @orig func_00120E60
 */

extern u32 heap_sys_alloc(u32 size, u32 align);
extern void util_mem_copy(void *dst, void *src, u32 nbytes);
extern s32 heap_find_range_first_fit_fwd(u32 size);
extern s32 heap_find_range_first_fit_back(u32 size);
extern s32 heap_find_range_best_fit_back(u32 size);

#define HEAP_RANGES (*(u32 * volatile *)(ps2_gp - 0x2750))
#define HEAP_RANGE_COUNT (*(volatile s32 *)(ps2_gp - 0x2754))
#define HEAP_ROVER_INDEX (*(volatile s32 *)(ps2_gp - 0x2758))

/* heap_alloc placement strategies (see the function doc). Plain ints so comparisons compile exactly as before. */
enum {
    HEAP_MODE_SYSTEM = 0,          /* heap_sys_alloc (libc malloc backed) */
    HEAP_MODE_FIRST_FIT_BACK = 1,  /* arena: first range that fits scanning backward, carved from its end */
    HEAP_MODE_FIRST_FIT_FRONT = 2, /* arena: first range that fits scanning forward, carved from its start */
    HEAP_MODE_BEST_FIT_BACK = 4    /* arena: best fit scanning backward, carved from its end */
};

static inline void disable_interrupts(void) {
    u32 status;
    do {
        __asm__ volatile(".word 0x42000039");
        __asm__ volatile(".word 0x0000040f");
        __asm__ volatile("mfc0 %0, $12" : "=r"(status));
    } while (status & 0x10000);
}

static inline void enable_interrupts(void) {
    __asm__ volatile(".word 0x42000038");
}

u32 heap_alloc(u32 size, s32 mode, s32 alignment) {
    u32 result;
    s32 is_first_try;
    s32 index;

    disable_interrupts();

    /* 00120EA0: slti $at, $s3, 2 (signed comparison) */
    if (alignment < 2) {
        alignment = 0x10;
    }

    is_first_try = 1;

    if (size == 0) {
        result = 0;
        enable_interrupts();
        return result;
    }

    while (1) {
        if (mode == HEAP_MODE_BEST_FIT_BACK || mode == HEAP_MODE_FIRST_FIT_BACK) {
            u32 aligned_size = size + alignment + 7;
            s32 rem = (s32)aligned_size % 4;
            if (rem != 0) {
                aligned_size += (4 - rem);
            }

            if (mode == HEAP_MODE_FIRST_FIT_BACK) {
                index = heap_find_range_first_fit_back(aligned_size);
            } else {
                index = heap_find_range_best_fit_back(aligned_size);
            }

            if (index >= 0) {
                u32 *slot = &HEAP_RANGES[index];
                slot[1] -= aligned_size;

                result = slot[1] + 8;
                u32 align_rem = result & (alignment - 1);
                if (align_rem != 0) {
                    result += (alignment - align_rem);
                }

                *(u32 *)(result - 4) = aligned_size;
                *(u32 *)(result - 8) = slot[1];

                if (slot[0] == slot[1] && HEAP_RANGE_COUNT >= 4) {
                    util_mem_copy(&slot[0], &slot[2], (HEAP_RANGE_COUNT - index - 1) * 4);
                    HEAP_RANGE_COUNT -= 2;
                    if (HEAP_ROVER_INDEX >= index + 2) {
                        HEAP_ROVER_INDEX -= 2;
                    }
                }
                break;
            }

            mode = HEAP_MODE_SYSTEM;
            is_first_try = 0;
        } else if (mode == HEAP_MODE_FIRST_FIT_FRONT) {
            u32 aligned_size = size + alignment + 7;
            s32 rem = (s32)aligned_size % 4;
            if (rem != 0) {
                aligned_size += (4 - rem);
            }

            index = heap_find_range_first_fit_fwd(aligned_size);
            if (index >= 0) {
                u32 *slot = &HEAP_RANGES[index];
                HEAP_ROVER_INDEX = index;

                result = slot[0] + 8;
                u32 align_rem = result & (alignment - 1);
                if (align_rem != 0) {
                    result += (alignment - align_rem);
                }

                *(u32 *)(result - 4) = aligned_size;
                *(u32 *)(result - 8) = slot[0];
                slot[0] += aligned_size;

                if (slot[0] == slot[1] && HEAP_RANGE_COUNT >= 4) {
                    util_mem_copy(&slot[0], &slot[2], (HEAP_RANGE_COUNT - index - 1) * 4);
                    HEAP_RANGE_COUNT -= 2;
                }
                break;
            }

            mode = HEAP_MODE_SYSTEM;
            is_first_try = 0;
        } else if (mode == HEAP_MODE_SYSTEM) {
            result = heap_sys_alloc(size, alignment & 0xff);
            if (result != 0 || !is_first_try) {
                break;
            }
            mode = HEAP_MODE_FIRST_FIT_FRONT;
            is_first_try = 0;
        } else {
            enable_interrupts();
            return 0;
        }
    }

    enable_interrupts();
    return result;
}
