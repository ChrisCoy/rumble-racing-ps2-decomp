/* @orig func_001B7DE0 0x001B7DE0 */
#include "ps2types.h"

/*
 * func_001B7DE0 (0x001B7DE0)
 *
 * Initializes a texture/surface or buffer descriptor in a structure table.
 * Computes power-of-two dimensions (using plzcw), strides, UV scale factors,
 * allocates memory via func_0012A9F0, and initializes it with func_001A7F90.
 */

struct Struct_001DD85C {
    u8 unk_00[0x18];      /* 0x00 */
    void *buffer;         /* 0x18 (0x1dd874 - 0x1dd85c) */
    s32 unk_1c;           /* 0x1C (0x1dd878 - 0x1dd85c) */
    s32 stride;           /* 0x20 (0x1dd87c - 0x1dd85c) */
    u32 log2_width;       /* 0x24 (0x1dd880 - 0x1dd85c) */
    u32 log2_height;      /* 0x28 (0x1dd884 - 0x1dd85c) */
    s32 width;            /* 0x2C (0x1dd888 - 0x1dd85c) */
    s32 height;           /* 0x30 (0x1dd88c - 0x1dd85c) */
    f32 u_scale;          /* 0x34 (0x1dd890 - 0x1dd85c) */
    f32 v_scale;          /* 0x38 (0x1dd894 - 0x1dd85c) */
    u8 pad_3c[0x10];      /* 0x3C */
    u8 active;            /* 0x4C (0x1dd8a8 - 0x1dd85c) */
};
_Static_assert(__builtin_offsetof(struct Struct_001DD85C, active) == 0x4C, "active");

extern void *gs_vram_alloc(void *ctx, s32 size);
extern void fmv_dma_build_frame(void *desc, u32 id, void *buf, s32 width, s32 height, s32 extra);

extern u8 D_001DD85C[];
extern u8 D_001F0260; /* gp - 0x1490 */

void mpeg_draw_frame(u32 index, s32 width, s32 height) {
    struct Struct_001DD85C *s = (struct Struct_001DD85C *)&D_001DD85C[index];
    u32 lz;
    u32 pw, ph;
    s32 block_w;
    s32 size;

    s->active = 1;
    s->width = width;
    s->height = height;

    /* R5900 plzcw instruction counts leading zeros minus 1 for positive integers */
    lz = __builtin_clz(width) - 1;
    pw = 0x1E - lz;
    if (width != (1 << pw)) {
        pw++;
    }
    s->log2_width = pw;

    lz = __builtin_clz(height) - 1;
    ph = 0x1E - lz;
    if (height != (1 << ph)) {
        ph++;
    }
    s->log2_height = ph;

    /* (1 << pw) / 64 with rounding towards zero / integer division behavior */
    block_w = (1 << s->log2_width) + 0x3F;
    if (block_w < 0) {
        block_w += 0x3F;
    }
    s->stride = block_w >> 6;

    s->u_scale = (f32)s->width / (f32)(1 << s->log2_width);
    s->v_scale = (f32)s->height / (f32)(1 << s->log2_height);

    size = (1 << s->log2_width) * ((1 << s->log2_height) * 4);
    if (size < 0) {
        size += 0xFF;
    }
    size >>= 8;

    s->buffer = gs_vram_alloc(&D_001F0260, size);

    fmv_dma_build_frame(s, index, s->buffer, s->width, s->height, 0);
}
