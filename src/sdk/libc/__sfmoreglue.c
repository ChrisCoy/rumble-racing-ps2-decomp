/* @orig func_00117C28 0x00117C28 */
#include "ps2types.h"

/*
 * Original name: __sfmoreglue
 *
 * Allocates and initializes a glue structure (struct glue) holding an array
 * of FILE/stream structures (e.g., BSD stdio __sfmoreglue).
 * Calls func_00118CB8 (malloc) to allocate sizeof(glue) + n * sizeof(FILE),
 * sets up the glue node, and zeroes the FILE structures using func_00119794 (memset).
 */

struct glue {
    struct glue *next;
    s32 niobs;
    void *iobs;
};

extern void *_malloc_r(void *context, u32 size);
extern void *memset(void *dest, s32 val, u32 len);

struct glue *__sfmoreglue(void *context, s32 n) {
    u32 total_files_size = (u32)n * 0x58;
    struct glue *g = (struct glue *)_malloc_r(context, total_files_size + sizeof(struct glue));

    if (g != NULL) {
        void *iobs = (void *)((u8 *)g + sizeof(struct glue));

        g->next = NULL;
        g->niobs = n;
        g->iobs = iobs;

        memset(iobs, 0, total_files_size);
        return g;
    }

    return NULL;
}
