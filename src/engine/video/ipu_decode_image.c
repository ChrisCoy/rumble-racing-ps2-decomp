/* @orig func_001A83A0 0x001A83A0 */
#include "ps2types.h"

/*
 * Callee prototypes
 */
extern s32 sceIpuSync(s32 mode);
extern void FlushCache(s32 mode);
extern void *heap_alloc(u32 size, u32 type, u32 align);
extern void heap_free(void *ptr);
extern void *gs_vram_alloc(void *heap, s32 size);
extern void fmv_dma_kick(void *ctx);
extern void fmv_dma_wait(void *ctx);
extern void fmv_dma_build_frame(void *ctx, void *src, void *dst, u32 w, u32 h, u8 mode);
extern void ipu_img_alloc_buffers(void);
extern void ipu_img_free_buffers(void);
extern void ipu_build_src_chain(void *dev, void *data, u32 extra);
extern u32 ipu_read_byte(void);
extern void ipu_dma_to_ipu_start(void *dev);
extern void ipu_dma_from_ipu_start(void *buf, s32 size);

/*
 * Global variables
 */
extern u32 *D_001ECE10;
extern u8 D_001F0260[];

/*
 * IPU Hardware registers
 */
#define REG_IPU_CMD  (*(volatile u32 *)0x10002000)
#define REG_IPU_CTRL (*(volatile u32 *)0x10002010)
#define REG_DMAC_STAT (*(volatile u32 *)0x1000E010)

struct TextureInfo {
    void *pixels;      /* 0x00 */
    u32 flags;         /* 0x04 */
    u32 width;         /* 0x08 */
    u32 height;        /* 0x0C */
    s32 blocks_x;      /* 0x10 */
    s32 log2_width;    /* 0x14 */
    s32 log2_height;   /* 0x18 */
    f32 u_scale;       /* 0x1C */
    f32 v_scale;       /* 0x20 */
};

/*
 * Decompresses/decodes image/video frame using PS2 IPU (Image Processing Unit).
 * Allocates metadata structure and decode buffers, transfers data to/from IPU,
 * computes power-of-two dimensions and texture coordinate scalers.
 */
struct TextureInfo *ipu_decode_image(u8 *src, u32 param_2) {
    struct TextureInfo *tex;
    u16 width, height;
    s32 num_blocks;
    void *decode_buf;
    u32 ipu_status;
    s32 lz;
    s32 log2_w, log2_h;
    s32 alloc_size;

    if (src == NULL) {
        return NULL;
    }

    ipu_img_alloc_buffers();

    tex = (struct TextureInfo *)heap_alloc(0x24, 2, 0x10);

    width = *(u16 *)(src + 8);
    height = *(u16 *)(src + 10);

    num_blocks = ((s32)width >> 4) * ((s32)height >> 4);
    decode_buf = heap_alloc(num_blocks * 0x400, 1, 0x40);

    ipu_build_src_chain((void *)*D_001ECE10, src + 0x10, param_2);

    REG_IPU_CTRL = 0x40000000;
    sceIpuSync(0);

    REG_IPU_CMD = 0;
    sceIpuSync(0);

    FlushCache(0); /* FlushCache */

    ipu_dma_to_ipu_start((void *)*D_001ECE10);
    ipu_dma_from_ipu_start(decode_buf, num_blocks);

    ipu_status = ipu_read_byte();

    REG_IPU_CTRL = (ipu_status & ~4) << 16;
    REG_IPU_CMD = 0x10010000 | (((ipu_status >> 2) & 1) << 24);

    while ((REG_DMAC_STAT & 8) == 0) {
        /* wait for DMA completion */
    }

    sceIpuSync(0);

    REG_IPU_CMD = 0x40000020;
    sceIpuSync(0);

    tex->width = width;
    tex->height = height;
    tex->flags = 0;

    /* Leading zero count calculation for width (plzcw) */
    lz = ps2_plzcw(width);
    log2_w = 0x1E - lz;
    if (width != (1 << log2_w)) {
        log2_w++;
    }
    tex->log2_width = log2_w;

    /* Leading zero count calculation for height (plzcw) */
    lz = ps2_plzcw(height);
    log2_h = 0x1E - lz;
    if (height != (1 << log2_h)) {
        log2_h++;
    }
    tex->log2_height = log2_h;

    tex->blocks_x = ((1 << tex->log2_width) + 0x3F) >> 6;

    alloc_size = ((1 << tex->log2_width) * (1 << tex->log2_height) * 4) >> 8;
    tex->pixels = gs_vram_alloc(D_001F0260, alloc_size);

    tex->u_scale = (f32)width / (f32)(1 << tex->log2_width);
    tex->v_scale = (f32)height / (f32)(1 << tex->log2_height);

    fmv_dma_build_frame(D_001ECE10 + 1, decode_buf, tex->pixels, width, height, 1);
    fmv_dma_kick(D_001ECE10 + 1);
    fmv_dma_wait(D_001ECE10 + 1);
    ipu_img_free_buffers();
    heap_free(decode_buf);

    return tex;
}
