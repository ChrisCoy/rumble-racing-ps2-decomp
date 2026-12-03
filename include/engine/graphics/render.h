#ifndef READABLE_RENDER_H
#define READABLE_RENDER_H
/*
 * Renderer state (the object behind g_render_state, D_001E9BA0, $gp-0x7B50): VU1 constant groups, a shadow of the GS
 * drawing-context registers with per-register dirty bits, and the packet-buffer cursor. render_flush_dirty_state turns
 * the dirty bits into VIF / GIF packets.
 *
 * TYPES ONLY (headers are not alias-mapped, see include/engine/graphics/text.h): never declare g_render_state here.
 *
 * Layout from render_init, render_init_gs_registers (which stores the GS register ADDRESSES of every shadow entry) and
 * render_flush_dirty_state. Fields nobody has proven are `unk_XX` / `_unk_XX`; every named field has a _Static_assert.
 */
#include "ps2types.h"

/* One GS register write as the GIF A+D format wants it: the 64-bit data, then the register address. */
typedef struct GsRegEntry {
    u64 data;                 /* 0x00 */
    u64 reg;                  /* 0x08 GS register address (0x42 = ALPHA_1, ...) */
} GsRegEntry;                 /* 0x10 */

/* GS register addresses the shadow entries carry (+1 for the second context where it exists). */
enum {
    GS_REG_PRMODE = 0x1B, GS_REG_PRMODECONT = 0x1A, GS_REG_TEXA = 0x3B,
    GS_REG_BITBLTBUF = 0x50, GS_REG_TRXPOS = 0x51, GS_REG_TRXREG = 0x52, GS_REG_TRXDIR = 0x53,
    GS_REG_ALPHA_1 = 0x42, GS_REG_SCISSOR_1 = 0x40, GS_REG_ZBUF_1 = 0x4E, GS_REG_FBA_1 = 0x4A, GS_REG_TEST_1 = 0x47,
    GS_REG_FRAME_1 = 0x4C, GS_REG_XYOFFSET_1 = 0x18, GS_REG_CLAMP_1 = 0x08, GS_REG_MIPTBP1_1 = 0x34, GS_REG_TEX0_1 = 0x06,
    GS_REG_TEX1_1 = 0x14
};

/* Shadow of one GS drawing context (the _1 or _2 register set), 0xC0 bytes. */
typedef struct GsContextShadow {
    GsRegEntry alpha;         /* 0x00 */
    GsRegEntry scissor;       /* 0x10 */
    GsRegEntry zbuf;          /* 0x20 data word = RenderState.zbuf_word */
    GsRegEntry fba;           /* 0x30 */
    GsRegEntry test;          /* 0x40 */
    GsRegEntry frame;         /* 0x50 */
    GsRegEntry xyoffset;      /* 0x60 */
    GsRegEntry clamp;         /* 0x70 */
    GsRegEntry miptbp1;       /* 0x80 */
    GsRegEntry tex0;          /* 0x90 */
    GsRegEntry tex1;          /* 0xA0 */
    u64 dirty;                /* 0xB0 one bit per entry above (GS_DIRTY_* below) */
    s32 tex_mode;             /* 0xB8 bit 0x10000 sends tex0 + (mode 1: clamp + miptbp1, 2/3: clamp, 4: nothing more) */
    u8  _unk_BC[4];           /* 0xBC */
} GsContextShadow;            /* 0xC0 */

/* One of the 8 VU1 matrices (4x4 floats, identity after render_init) plus a "valid" byte; bits 0..7 of RenderState.dirty
   select the slot render_flush_dirty_state uploads. 0x50 bytes. */
typedef struct RenderMatrixSlot {
    f32 m[16];                /* 0x00 */
    u8  valid;                /* 0x40 set by the setters, the flush skips slots with 0 */
    u8  _unk_41[0x0F];        /* 0x41 */
} RenderMatrixSlot;           /* 0x50 */

typedef struct RenderState {
    RenderMatrixSlot matrices[8];       /* 0x000 */
    GsContextShadow contexts[2];      /* 0x280 context 1, context 2 at +0x340 */
    u32  matrix_block[12][4];         /* 0x400 render_load_matrix_block, uploaded to VU1 address 0x0C */
    u32  vif_template[4];             /* 0x4C0 16-byte VIF record template (word 3 is replaced per record) */
    f32  vectors_4D0[0xA0 / 4];       /* 0x4D0 single vectors / pairs with their own dirty bits (VU1 0x7A, 0x7E, 0x77, 0x78 ...); render_init sets 0x4D0 and 0x4E0 to 128.0 x4 */
    u32  packet_buffer;               /* 0x570 address, 2 rows of 160000 bytes */
    u32  packet_cursor;               /* 0x574 = packet_buffer + row * 160000 + col * 16 */
    u8  *item_pool;                   /* 0x578 200 slots of 0x800 bytes (render_item_alloc) */
    s32  item_index;                  /* 0x57C first slot render_item_alloc inspects */
    s32  item_count;                  /* 0x580 slots in use */
    u32  zbuf_word;                   /* 0x584 */
    s32  ucode_row;                   /* 0x588 table row (16-byte steps) choosing the VU1 microprogram address */
    s32  ucode_col;                   /* 0x58C table column (8-byte steps) */
    GsRegEntry misc_regs[7];          /* 0x590 PRMODE, PRMODECONT, TEXA, BITBLTBUF, TRXDIR, TRXPOS, TRXREG (register ids from render_init_gs_registers) */
    u64  dirty;                       /* 0x600 */
    s32  packet_qwords;               /* 0x608 length of the packet written by render_flush_dirty_state */
    u32  _unk_60C;                    /* 0x60C 10000 after render_init; 0015FDF0 and 00160E40 set 127 around their draw and restore it */
    s32  col;                         /* 0x610 */
    s32  row;                         /* 0x614 */
} RenderState;

/* GsContextShadow.dirty bits: which shadow entry has to be sent (render_flush_dirty_state part 2) */
#define GS_DIRTY_ALPHA     0x40000
#define GS_DIRTY_SCISSOR   0x400
#define GS_DIRTY_ZBUF      0x1000
#define GS_DIRTY_FBA       0x100000000ULL
#define GS_DIRTY_TEST      0x2000000
#define GS_DIRTY_FRAME     0x400000
#define GS_DIRTY_XYOFFSET  0x800000
#define GS_DIRTY_CLAMP     0x1000000
#define GS_DIRTY_TEX0      0x10000        /* tex0, plus clamp / miptbp1 by tex_mode */
#define GS_DIRTY_TEX1      0x4000

/* RenderState.dirty bits that map to GS registers kept in misc_regs[] / the matrix block */
#define RS_DIRTY_PRMODE         0x20000          /* PRMODECONT then PRMODE */
#define RS_DIRTY_PRMODECONT     0x8000000000ULL  /* PRMODECONT alone */
#define RS_DIRTY_TEXA           0x80000
#define RS_DIRTY_IMAGE_TRANSFER 0x10000000       /* BITBLTBUF, TRXPOS, TRXREG, TRXDIR */
#define RS_DIRTY_MATRIX_BLOCK   0x800            /* uploaded to VU1 address 0x0C */
#define RS_DIRTY_UCODE_ROW      0x100
#define RS_DIRTY_UCODE_COL      0x200
#define RS_DIRTY_VECTOR_4D0     0x8000000
#define RS_DIRTY_VECTOR_4E0     0x20000000

/* Byte offset of misc_regs[k] / of a GsContextShadow field (for the untyped packet-building code) */
#define RS_MISC_REG(k)  __builtin_offsetof(RenderState, misc_regs[k])
#define GS_CTX_FIELD(f) __builtin_offsetof(GsContextShadow, f)

#define RENDER_ASSERT_OFFSET(type, field, off) \
    _Static_assert(__builtin_offsetof(type, field) == (off), #type "." #field " is not at " #off)

_Static_assert(sizeof(u8 *) == 4, "RenderState assumes 32-bit pointers");
_Static_assert(sizeof(GsRegEntry) == 0x10, "GsRegEntry size");
_Static_assert(sizeof(GsContextShadow) == 0xC0, "GsContextShadow size");
RENDER_ASSERT_OFFSET(GsContextShadow, zbuf, 0x20);
RENDER_ASSERT_OFFSET(GsContextShadow, tex0, 0x90);
RENDER_ASSERT_OFFSET(GsContextShadow, tex1, 0xA0);
RENDER_ASSERT_OFFSET(GsContextShadow, dirty, 0xB0);
RENDER_ASSERT_OFFSET(GsContextShadow, tex_mode, 0xB8);
_Static_assert(sizeof(RenderMatrixSlot) == 0x50, "RenderMatrixSlot size");
RENDER_ASSERT_OFFSET(RenderMatrixSlot, valid, 0x40);
RENDER_ASSERT_OFFSET(RenderState, contexts, 0x280);
_Static_assert(__builtin_offsetof(RenderState, contexts[1]) == 0x340, "context 2 shadow");
RENDER_ASSERT_OFFSET(RenderState, matrix_block, 0x400);
RENDER_ASSERT_OFFSET(RenderState, vif_template, 0x4C0);
RENDER_ASSERT_OFFSET(RenderState, vectors_4D0, 0x4D0);
RENDER_ASSERT_OFFSET(RenderState, packet_buffer, 0x570);
RENDER_ASSERT_OFFSET(RenderState, packet_cursor, 0x574);
RENDER_ASSERT_OFFSET(RenderState, item_pool, 0x578);
RENDER_ASSERT_OFFSET(RenderState, item_index, 0x57C);
RENDER_ASSERT_OFFSET(RenderState, item_count, 0x580);
RENDER_ASSERT_OFFSET(RenderState, zbuf_word, 0x584);
RENDER_ASSERT_OFFSET(RenderState, ucode_row, 0x588);
RENDER_ASSERT_OFFSET(RenderState, ucode_col, 0x58C);
RENDER_ASSERT_OFFSET(RenderState, misc_regs, 0x590);
RENDER_ASSERT_OFFSET(RenderState, dirty, 0x600);
RENDER_ASSERT_OFFSET(RenderState, packet_qwords, 0x608);
RENDER_ASSERT_OFFSET(RenderState, col, 0x610);
RENDER_ASSERT_OFFSET(RenderState, row, 0x614);

#endif /* READABLE_RENDER_H */
