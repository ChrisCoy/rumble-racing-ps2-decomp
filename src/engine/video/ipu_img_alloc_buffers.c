#include "ps2types.h"
#include "engine/video/fmv_dma.h"

extern u32 *D_001ECE10;                               /* IpuDecoderCtx ($gp-0x48E0) */
extern void fmv_dma_alloc(FmvDmaCtx *ctx);            /* func_001A7B70 */
extern u32 heap_alloc(u32 size, u32 mode, u32 align); /* func_00120E60 */

/* Allocates the GIF upload buffers and 0x810-byte toIPU DMA tag buffer for IPU image decoding. */
void ipu_img_alloc_buffers(void)
{
    fmv_dma_alloc((FmvDmaCtx *)(D_001ECE10 + 1));
    *D_001ECE10 = heap_alloc(0x810, 1, 0x40);
}
