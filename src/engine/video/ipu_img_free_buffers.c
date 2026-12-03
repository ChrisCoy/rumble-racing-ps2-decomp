#include "ps2types.h"
#include "engine/video/fmv_dma.h"

extern void fmv_dma_free(FmvDmaCtx *ctx); /* func_001A7BC0 */
extern void heap_free(u32 ptr);           /* func_00121230 */

/* Frees the GIF upload buffers and toIPU DMA tag buffer on D_001ECE10 ($gp-0x48E0). */
void ipu_img_free_buffers(void)
{
    fmv_dma_free((FmvDmaCtx *)((u32 *)GP32(-0x48E0) + 1));
    heap_free(*(u32 *)GP32(-0x48E0));
    *(u32 *)GP32(-0x48E0) = 0;
}
