#ifndef READABLE_PRIM_H
#define READABLE_PRIM_H
/*
 * Immediate-mode 2D/3D primitive & sprite renderer context (g_prim_ctx at D_001EB0B0, $gp-0x6640).
 * TYPES ONLY (headers are not alias-mapped, see include/engine/graphics/text.h).
 */
#include "ps2types.h"

#define PRIM_DMA_FRAME_SIZE 0x19640u
#define PRIM_DMA_POOL_SIZE  (PRIM_DMA_FRAME_SIZE * 2u) /* 0x32C80: double-buffered GIF packet pool */

typedef struct PrimContext {
    f32 screen_mtx[4][4];     /* 0x00: 2D normalized -> GS screen-space matrix */
    f32 norm_mtx[4][4];       /* 0x40: screen_mtx scaled by 1/1748 */
    union {
        void *dma_pool_ptr;
        s32   dma_pool_addr;
        u32   dma_pool_u32;
    };                        /* 0x80: heap-allocated 0x32C80-byte GIF packet pool */
    union {
        u32  *dma_cursor;
        s32   dma_cursor_addr;
    };                        /* 0x84: current write pointer in active frame's half-pool */
    s32 qwc_count;            /* 0x88: quadwords written this frame */
    s32 frame_idx;            /* 0x8C: active double-buffer index (0 or 1) */
    void *custom_matrix;      /* 0x90: override 4x4 matrix (NULL = use screen_mtx at +0x00) */
    s32 vp_x;                 /* 0x94: viewport X */
    s32 vp_y;                 /* 0x98: viewport Y */
    s32 vp_w;                 /* 0x9C: viewport width (default 512) */
    s32 vp_h;                 /* 0xA0: viewport height (default 448) */
    s32 screen_w;             /* 0xA4: framebuffer width (default 512) */
    s32 screen_h;             /* 0xA8: framebuffer height (default 224) */
    f32 aspect_x;             /* 0xAC: X aspect scale (default 1.0) */
    f32 aspect_y;             /* 0xB0: Y aspect scale (default 0.5) */
    f32 scale_x;              /* 0xB4: extra X scale (default 1.0) */
    f32 scale_y;              /* 0xB8: extra Y scale (default 1.0) */
    u32 _unk_BC;              /* 0xBC */
    union {
        f32 default_color_f[4];
        u32 default_color_u[4];
    };                        /* 0xC0..0xCF: default RGBA (init 0.5, 0.5, 0.5, 1.0) */
} PrimContext;

#define PRIM_ASSERT_OFFSET(field, off) \
    _Static_assert(__builtin_offsetof(PrimContext, field) == (off), "PrimContext." #field " is not at " #off)

PRIM_ASSERT_OFFSET(screen_mtx, 0x00);
PRIM_ASSERT_OFFSET(norm_mtx, 0x40);
PRIM_ASSERT_OFFSET(dma_pool_ptr, 0x80);
PRIM_ASSERT_OFFSET(dma_cursor, 0x84);
PRIM_ASSERT_OFFSET(qwc_count, 0x88);
PRIM_ASSERT_OFFSET(frame_idx, 0x8C);
PRIM_ASSERT_OFFSET(custom_matrix, 0x90);
PRIM_ASSERT_OFFSET(vp_x, 0x94);
PRIM_ASSERT_OFFSET(screen_w, 0xA4);
PRIM_ASSERT_OFFSET(aspect_x, 0xAC);
PRIM_ASSERT_OFFSET(scale_x, 0xB4);
PRIM_ASSERT_OFFSET(default_color_f, 0xC0);

#endif /* READABLE_PRIM_H */
