/* @orig func_00161890 0x00161890 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern void gs_ot_select_layer(s32 param); /* func_0012C1B0 */
extern void gs_ot_set_mode(u8 flag, f32 value); /* func_0012C270 */
extern void gs_ot_add_ref(u32 src, u32 qwc); /* func_0012C290 */
extern void gs_ot_add_copy(u32 arg0, u32 arg1); /* func_0012C340 */
extern void render_flush_dirty_state(void); /* func_0012DF70 */

/* Render/GS packet context: pointer at gp-0x7B50 */
struct GsCtx {
    u8  pad000[0x280];
    u64 reg_280;            /* 0x280 */
    u8  pad288[0xA8];
    u64 dirty_330;          /* 0x330 */
    u8  pad338[0x8];
    u64 reg_340;            /* 0x340 (0x280 + 0xC0) */
    u8  pad348[0xA8];
    u64 dirty_3F0;          /* 0x3F0 (0x340 + 0xB0) */
    u8  pad3F8[0xE8];
    u32 color_4E0[4];       /* 0x4E0 */
    u8  pad4F0[0xC];
    u32 reg_4FC;            /* 0x4FC */
    u8  pad500[0x70];
    u32 base_570;           /* 0x570 */
    u32 cursor_574;         /* 0x574 */
    u8  pad578[0x10];
    s32 mode_588;           /* 0x588 */
    u8  pad58C[0x74];
    u64 dirty_600;          /* 0x600 */
    s32 pending_608;        /* 0x608 */
    u8  pad60C[0x4];
    s32 used_610;           /* 0x610 */
    s32 buf_614;            /* 0x614 */
};

/* Model draw node (linked through +0x24) */
struct DrawNode {
    u8  pad00[0x10];
    u8 *info;               /* 0x10: s16 count @0, s32 packet size @4, colors @0x44.., flags @0x5F */
    u8  pad14[0x4];
    struct DrawNode **children; /* 0x18 */
    u8  pad1C[0x8];
    struct DrawNode *next;  /* 0x24 */
    u32 packet;             /* 0x28 */
};

/* Object with an optional pending DMA chain at +0x7F0 */
struct DmaOwner {
    u8  pad[0x7F0];
    u32 chain;              /* 0x7F0 */
};

extern struct GsCtx *D_FFFF84B0;    /* gp-0x7B50 */
extern struct DmaOwner *D_00000610; /* gp+0x610 */

/* Reserved: GCC never allocates or saves them; they hold the original's variables and are saved in its layout (frame 0xC0:
 * f20 at sp+0, s0..s8 at 0x10..0x9F). 0012DF70 copies a partly uninitialised stack matrix that
 * lies on this frame's remains to the DMA buffer (tree 00166480). */
register u64 r_s0 __asm__("$16");
register u64 r_s1 __asm__("$17");
register u64 r_s2 __asm__("$18");
register u64 r_s3 __asm__("$19");
register u64 r_s4 __asm__("$20");
register u64 r_s5 __asm__("$21");
register u64 r_s6 __asm__("$22");
register u64 r_s7 __asm__("$23");
register u64 r_s8 __asm__("$30");
register f32 r_f20 __asm__("$f20");

/* Flush the packet buffer if func_0012DF70 queued data, then advance the cursor. */
static void flush_pending(void)
{
    struct GsCtx *ctx = D_FFFF84B0;
    if (ctx->pending_608 != 0) {
        gs_ot_add_copy(ctx->cursor_574, ctx->pending_608);
        ctx = D_FFFF84B0;
        ctx->used_610 += ctx->pending_608;
        ctx = D_FFFF84B0;
        ctx->cursor_574 = ctx->base_570 + ctx->buf_614 * 160000 + ctx->used_610 * 16;
        D_FFFF84B0->pending_608 = 0;
    }
}

/*
 * func_00161890:
 * Draws a two-level model node list: for every top-level node it sets the GS
 * state (alpha, fog/test registers selected by `flags`), kicks its packet, then
 * draws each child with its RGBA color and blend flags.
 * EABI args: f12 = alpha, a0 unused, a1 = model, a2/a3 = DMA owners, t0 = flags.
 */
void track_draw_node_list(f32 alpha_arg, void *unused_a0, u8 *model, struct DmaOwner *ownerA_arg,
                   struct DmaOwner *ownerB_arg, u32 flags_arg)
{
    volatile u64 save[20];
    struct GsCtx *ctx;

    (void)unused_a0;

    *(volatile f32 *)&save[0] = r_f20;
    save[2] = r_s0;
    save[3] = 0;
    save[4] = r_s1;
    save[5] = 0;
    save[6] = r_s2;
    save[7] = 0;
    save[8] = r_s3;
    save[9] = 0;
    save[10] = r_s4;
    save[11] = 0;
    save[12] = r_s5;
    save[13] = 0;
    save[14] = r_s6;
    save[15] = 0;
    save[16] = r_s7;
    save[17] = 0;
    save[18] = r_s8;
    save[19] = 0;
    r_f20 = alpha_arg;
    r_s7 = (u64)(s64)(s32)ownerA_arg;
    r_s5 = (u64)(s64)(s32)ownerB_arg;
    r_s4 = (u64)(s64)(s32)flags_arg;
#define alpha  r_f20
#define j      ((s32)r_s0)
#define nchild ((s32)r_s1)
#define child  ((struct DrawNode *)(u32)r_s2)
#define node   ((struct DrawNode *)(u32)r_s3)
#define flags  ((u32)r_s4)
#define ownerB ((struct DmaOwner *)(u32)r_s5)
#define i      ((s32)r_s6)
#define ownerA ((struct DmaOwner *)(u32)r_s7)
#define count  ((s32)r_s8)

    ctx = D_FFFF84B0;
    ctx->dirty_600 = 0;
    ctx = D_FFFF84B0;
    ctx->dirty_330 = 0;
    ctx->dirty_3F0 = 0;

    r_s8 = (u64)(s64)**(s16 **)(model + 0x10);
    r_s3 = (u64)(s64)(s32)**(struct DrawNode ***)(model + 0x18);

    for (r_s6 = 0; i < count; r_s6 = (u64)(s64)(i + 1)) {
        gs_ot_select_layer(*(s8 *)(node->info + 0x5E));
        if (flags & 1) {
            gs_ot_set_mode(0, alpha);
        } else {
            gs_ot_set_mode(1, 0.0f);
        }
        if (ownerA->chain != 0) {
            gs_ot_add_ref((u32)ownerA, ownerA->chain);
        }

        D_FFFF84B0->mode_588 = *(s16 *)(node->info + 0x5C);
        D_FFFF84B0->dirty_600 |= 0x100;
        D_FFFF84B0->dirty_600 |= 0x80000000ULL;

        if (flags & 2) {
            u64 val;
            ctx = D_FFFF84B0;
            if (flags & 4) {
                val = ((u64)((flags >> 16) & 0xFFFF) << 32) | 0x64;
            } else {
                val = 0x44;
            }
            ctx->reg_280 = val;
            ctx->dirty_330 |= 0x40000;
            ctx->reg_340 = val;
            ctx->dirty_3F0 |= 0x40000;
        }

        render_flush_dirty_state();
        flush_pending();

        if (*(s32 *)(node->info + 4) != 0) {
            gs_ot_add_ref(node->packet, *(s32 *)(node->info + 4) >> 2);
        }

        r_s1 = (u64)(s64)*(s16 *)node->info;
        if (nchild != 0) {
            r_s2 = (u64)(s64)(s32)*node->children;

            for (r_s0 = 0; j < nchild; r_s0 = (u64)(s64)(j + 1)) {
                u32 color[4] __attribute__((aligned(16)));
                u8 cflags;
                struct DmaOwner *gpOwner;

                if (ownerB->chain != 0) {
                    gs_ot_add_ref((u32)ownerB, ownerB->chain);
                }

                color[0] = child->info[0x44];
                color[1] = child->info[0x45];
                color[2] = child->info[0x46];
                color[3] = (s32)((f32)child->info[0x47] * 1.0f);

                /* lq/sq: 128-bit copy of the color into the context */
                ctx = D_FFFF84B0;
                ctx->color_4E0[0] = color[0];
                ctx->color_4E0[1] = color[1];
                ctx->color_4E0[2] = color[2];
                ctx->color_4E0[3] = color[3];
                D_FFFF84B0->dirty_600 |= 0x20000000;

                cflags = child->info[0x5F];
                if (cflags & 2) {
                    D_FFFF84B0->reg_4FC = 0x40000000;
                    D_FFFF84B0->dirty_600 |= 0x40000000;
                }
                if (cflags & 4) {
                    D_FFFF84B0->reg_4FC = 0xC0000000;
                    D_FFFF84B0->dirty_600 |= 0x40000000;
                }

                D_FFFF84B0->mode_588 = 3;
                D_FFFF84B0->dirty_600 |= 0x100;
                D_FFFF84B0->dirty_600 |= 0x80000000ULL;

                render_flush_dirty_state();
                flush_pending();

                if (*(s32 *)(child->info + 4) != 0) {
                    gs_ot_add_ref(child->packet, *(s32 *)(child->info + 4) >> 2);
                }

                gpOwner = D_00000610;
                if (gpOwner->chain != 0) {
                    gs_ot_add_ref((u32)gpOwner, gpOwner->chain);
                }

                r_s2 = (u64)(s64)(s32)child->next;
            }
        }

        r_s3 = (u64)(s64)(s32)node->next;
    }

    r_f20 = *(volatile f32 *)&save[0];
    r_s0 = save[2];
    r_s1 = save[4];
    r_s2 = save[6];
    r_s3 = save[8];
    r_s4 = save[10];
    r_s5 = save[12];
    r_s6 = save[14];
    r_s7 = save[16];
    r_s8 = save[18];
#undef alpha
#undef j
#undef nchild
#undef child
#undef node
#undef flags
#undef ownerB
#undef i
#undef ownerA
#undef count
}
