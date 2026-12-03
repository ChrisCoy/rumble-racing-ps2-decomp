/* @orig func_0012AEA0 0x0012AEA0 */
#include "ps2types.h"
#include "engine/graphics/gs_vram.h"

extern s32 gs_vram_alloc(GsVramAlloc *alloc, s32 size);  /* func_0012A9F0 */
extern s32 gs_vram_largest_free(GsVramAlloc *alloc);  /* func_0012AB90 */

extern s8 g_gs_vram_texture_allocs[];
/* Extra blocks needed for a texture whose last page is filled up to (row, column) in 8-pixel steps: 4 rows x 8 columns of s8. */
#define GS_VRAM_SLACK_TABLE ((s8 *)(ps2_gp - 0x7C60))

/**
 * gs_vram_alloc_texture - allocate GS memory for a width x height texture and return its block address.
 * Pages are 64x32 pixels (32 blocks each): pages_x = ceil(width / 64), pages_y = ceil(height / 32). A small table of
 * bytes at gp-0x7C60 (indexed by the remainders in 8-pixel steps) gives the alignment slack, and the request is
 * slack + 1 + (pages * 0x20 - 1) blocks. The allocator with the larger gs_vram_largest_free wins (index 1 only when
 * strictly larger) and the result is gs_vram_alloc(...) + (index << 16): text_font_destroy decodes that index from bits
 * 16-17. Callers: text_font_create, 001CBF20.
 * @orig func_0012AEA0
 */
s32 gs_vram_alloc_texture(s32 width, s32 height) {
    s32 pages_x;
    s32 pages_y;
    s32 last_col;
    s32 last_row;
    s32 slack;
    s32 best_alloc;
    s32 best_free;
    s32 i, j;
    u8 *row;

    /* Division / round adjustments for width (by 64) */
    pages_x = width + 0x3f;
    if (pages_x < 0) {
        pages_x += 0x3f;
    }
    pages_x >>= 6;

    /* Division / round adjustments for height (by 32) */
    pages_y = height + 0x1f;
    if (pages_y < 0) {
        pages_y += 0x1f;
    }
    pages_y >>= 5;

    /* Grid index calculations */
    last_col = width - 1;
    if (last_col < 0) {
        last_col = (last_col & 0x3f) - 0x40;
    } else {
        last_col &= 0x3f;
    }
    if (last_col < 0) {
        last_col += 7;
    }
    last_col >>= 3;

    last_row = height - 1;
    if (last_row < 0) {
        last_row = (last_row & 0x1f) - 0x20;
    } else {
        last_row &= 0x1f;
    }
    if (last_row < 0) {
        last_row += 7;
    }
    last_row >>= 3;

    /* Find max value in grid */
    row = (u8 *)GS_VRAM_SLACK_TABLE;
    slack = (s8)row[0];

    for (i = 0; i <= last_row; i++) {
        for (j = 0; j <= last_col; j++) {
            s32 val = (s8)row[j];
            if (val > slack) {
                slack = val;
            }
        }
        row += 8;
    }

    /* Pick the texture allocator with the larger free block (index 1 only when strictly larger). */
    best_free = gs_vram_largest_free((GsVramAlloc *)GS_VRAM_TEXTURE_ALLOCS_ADDR);
    best_alloc = 0;

    for (i = 0; i < GS_VRAM_TEXTURE_ALLOCATORS; i++) {
        s32 metric = gs_vram_largest_free((GsVramAlloc *)(GS_VRAM_TEXTURE_ALLOCS_ADDR + (i & 0xff) * GS_VRAM_ALLOC_BYTES));
        if (metric > best_free) {
            best_free = metric;
            best_alloc = i;
        }
    }

    return gs_vram_alloc((GsVramAlloc *)(GS_VRAM_TEXTURE_ALLOCS_ADDR + best_alloc * GS_VRAM_ALLOC_BYTES),
                         slack + 1 + (pages_x * pages_y * GS_VRAM_BLOCKS_PER_PAGE - 1)) + (best_alloc << 16);
}
