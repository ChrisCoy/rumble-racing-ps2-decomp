/* @orig func_001A7F90 0x001A7F90 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern void fmv_dma_reset(void *state);
extern void fmv_dma_add_ref(void *dst, u32 offset, u32 size);
extern void fmv_dma_add_texflush(void *state);
extern void fmv_dma_add_block_hdr(void *dst, u32 arg1, u32 shiftVal, s32 x, s32 y);
extern void fmv_dma_add_trxdir_end(void *state);

/*
 * func_001A7F90:
 * Subdivides a 2D region into 16x16 blocks and processes them row-by-row or
 * column-by-column depending on mode/orientation flag, transferring 0x40-byte chunks.
 *
 * Parameters:
 *   a0: destination pointer / state
 *   a1: source / offset buffer
 *   a2: unused / passed param
 *   a3: width (signed)
 *   t0 (passed via caller/reg): height (signed)
 */
void fmv_dma_build_frame(void *dst, u32 bufOffset, u32 arg2, s32 width, s32 height, u8 mode) {
    s32 numBlocksX;
    s32 numBlocksY;
    u32 shift;
    u32 mask;
    s32 lz;
    s32 x, y;
    u32 offset;

    /* Compute number of 16-pixel blocks: (val + 15) >> 4 if negative, else val >> 4 */
    if (width < 0) {
        numBlocksX = (width + 15) >> 4;
    } else {
        numBlocksX = width >> 4;
    }

    if (height < 0) {
        numBlocksY = (height + 15) >> 4;
    } else {
        numBlocksY = height >> 4;
    }

    lz = (s32)ps2_plzcw(width);
    shift = 0x1e - lz;
    mask = 1U << shift;
    if (width != mask) {
        shift++;
    }

    fmv_dma_reset(dst);
    offset = bufOffset;
    fmv_dma_add_texflush(dst);

    if (mode == 0) {
        for (x = 0; x < numBlocksX; x++) {
            for (y = 0; y < numBlocksY; y++) {
                fmv_dma_add_block_hdr(dst, arg2, 1U << shift, x << 4, y << 4);
                fmv_dma_add_ref(dst, offset, 0x40);
                offset += 0x400;
            }
        }
    } else if (mode == 1) {
        for (y = 0; y < numBlocksY; y++) {
            for (x = 0; x < numBlocksX; x++) {
                fmv_dma_add_block_hdr(dst, arg2, 1U << shift, x << 4, y << 4);
                fmv_dma_add_ref(dst, offset, 0x40);
                offset += 0x400;
            }
        }
    }

    fmv_dma_add_trxdir_end(dst);
}
