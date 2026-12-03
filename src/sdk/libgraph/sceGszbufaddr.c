/* @orig func_00100578 0x00100578 */
#include "ps2types.h"

extern u64 *gs_get_graph_state(void);

/*
 * func_00100578 (sceGszbufaddr)
 * Computes GS Z-buffer / frame buffer address offset or allocation size
 * based on format/flags, width, and height.
 */
s32 sceGszbufaddr(s32 format_in, s32 width_in, s32 height_in) {
    s16 format = (s16)format_in;
    s16 width = (s16)width_in;
    s16 height = (s16)height_in;
    u64 *pContext;
    s32 w_aligned;
    s32 h_aligned;
    s32 blocks;

    pContext = gs_get_graph_state();

    /* Align width: (width + 63) / 64 for width >= 0 */
    if (width + 0x3F > -1) {
        w_aligned = width + 0x3F;
    } else {
        w_aligned = width + 0x7E;
    }
    w_aligned >>= 6;

    /* Align height depending on format bit 1 (e.g. 16-bit vs 32-bit Z buffer) */
    if (format & 2) {
        if (height + 0x3F > -1) {
            h_aligned = height + 0x3F;
        } else {
            h_aligned = height + 0x7E;
        }
        h_aligned >>= 6;
    } else {
        if (height + 0x1F > -1) {
            h_aligned = height + 0x1F;
        } else {
            h_aligned = height + 0x3E;
        }
        h_aligned >>= 5;
    }

    blocks = w_aligned * h_aligned;

    /* Check context mode/pixel format */
    if ((*pContext & 0xFFFF0000FFFFULL) == 1) {
        return (blocks << 16) >> 16;
    } else {
        return (blocks << 17) >> 16;
    }
}
