#include "ps2types.h"
#include "engine/video/fmv_dma.h"

extern u32 *D_001ECE10;                    /* IpuDecoderCtx ($gp-0x48E0) */
extern void sceIpuInit(void);
extern void fmv_dma_init(FmvDmaCtx *ctx);  /* func_001A7B60 */
extern void fmv_dma_reset(FmvDmaCtx *ctx); /* func_001A7C00 */

/* Initializes the IPU hardware and resets the still-image decoder context. */
void ipu_img_init(void)
{
    sceIpuInit();
    fmv_dma_init((FmvDmaCtx *)(D_001ECE10 + 1));
    *D_001ECE10 = 0;
    fmv_dma_reset((FmvDmaCtx *)(D_001ECE10 + 1));
}
