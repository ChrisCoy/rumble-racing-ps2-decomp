/* @orig func_0012B3A0 0x0012B3A0 */
#include "ps2types.h"

/* Forward declarations */
typedef struct Range Range;

extern void text_gradient_update_span(Range *range); /* func_0012B080 */
extern char *strcpy(char *dst, const char *src);   /* strcpy */
extern void text_batch_begin(u32 a0, u32 a1); /* func_001290F0 */
extern void text_render_string(u32 font, void *ctx, const char *str); /* func_00129380 */
extern s32 text_batch_end(u32 a0, u32 *out_val); /* func_00129E00 */
extern void gs_ot_add_copy(u32 val, s32 qwc); /* func_0012C340 */

extern u8 *g_text_manager; /* D_001E9AB0 */

/**
 * text_draw - print `text` at (x, y) with the current draw state (text_set_* ); mode is text_set_immediate_mode.
 *   queued (0, default): copies the draw state field by field into the next entry of the current font's queue
 *     (TextQueue, up to 256 entries; text_flush_queued renders it later), including the wrap box (only when wrapping is
 *     on) and the gradient stops (only when gradient mode is on); the font switches to triangle-strip batches
 *     (batch_mode 1) when a gradient or a rotation is set. No bounds check on the queue count.
 *   immediate (1): stores x / y in the live state, builds the packet right now in the EE scratchpad (0x70000000) with
 *     text_batch_begin / text_render_string / text_batch_end and submits it with gs_ot_add_copy.
 * The body is kept in its original raw form (u8 pointers and byte offsets, see text.h for the TextState / TextQueue / TextFont
 * layouts): the same copy through typed TextState pointers changes one loop-compare operand order and no longer matches.
 * EABI: text in $a0, x / y in $f12 / $f13, the same registers as (f32, f32, const char *): that is the order every C
 * caller uses. About 40 callers (HUD, menus).
 * @orig func_0012B3A0
 */
void text_draw(f32 x, f32 y, const char *text)
{
    u8 *mgr = g_text_manager;
    u8 mode = *(u8 *)(mgr + 0x200);

    if (mode == 0) {
        s32 font_slot = *(s32 *)(mgr + 0xd8);
        u8 *cur = mgr + 0x3c;
        /* font_slot * 0x1c404 = font_slot * 115716 */
        /* Assembly: sll 3, sub, sll 4, add, sll 8, add, sll 2 -> ((((x*7)<<4)+x)<<8+x)<<2 = 115716*x */
        u8 *group_base = *(u8 **)(mgr + 0x34) + font_slot * 0x1c404;
        s32 count = *(s32 *)(group_base + 0x1c400);
        *(s32 *)(group_base + 0x1c400) = count + 1;

        /* count * 0x1c4 = count * 452 */
        /* Assembly: sll 3, sub, sll 4, add, sll 2 -> ((count*7)<<4+count)<<2 = 452*count */
        u8 *entry = group_base + count * 0x1c4;

        strcpy((char *)(entry + 0xc4), text);

        *(f32 *)(entry + 0x6c) = x;
        *(f32 *)(entry + 0x70) = y;

        *(u32 *)(entry + 0x9c) = *(u32 *)(cur + 0x9c);
        *(s8 *)(entry + 0xa0) = *(s8 *)(cur + 0xa0);

        *(f32 *)(entry + 0x58) = *(f32 *)(cur + 0x58);
        *(f32 *)(entry + 0x74) = *(f32 *)(cur + 0x74);
        *(f32 *)(entry + 0x78) = *(f32 *)(cur + 0x78);
        *(f32 *)(entry + 0x7c) = *(f32 *)(cur + 0x7c);
        *(f32 *)(entry + 0x80) = *(f32 *)(cur + 0x80);
        *(f32 *)(entry + 0x84) = *(f32 *)(cur + 0x84);

        *(u32 *)(entry + 0x5c) = *(u32 *)(cur + 0x5c);
        *(u32 *)(entry + 0x60) = *(u32 *)(cur + 0x60);
        *(u32 *)(entry + 0x64) = *(u32 *)(cur + 0x64);
        *(u32 *)(entry + 0x68) = *(u32 *)(cur + 0x68);

        *(u8 *)(entry + 0xa1) = *(u8 *)(cur + 0xa1);
        if (*(u8 *)(entry + 0xa1) != 0) {
            *(f32 *)(entry + 0x88) = *(f32 *)(cur + 0x88);
            *(f32 *)(entry + 0x8c) = *(f32 *)(cur + 0x8c);
            *(f32 *)(entry + 0x90) = *(f32 *)(cur + 0x90);
            *(f32 *)(entry + 0x94) = *(f32 *)(cur + 0x94);
        }

        *(u32 *)(entry + 0x98) = *(u32 *)(cur + 0x98);
        *(s8 *)(entry + 0xa2) = *(s8 *)(cur + 0xa2);

        *(f32 *)(entry + 0xa4) = *(f32 *)(cur + 0xa4);
        *(f32 *)(entry + 0xa8) = *(f32 *)(cur + 0xa8);
        *(f32 *)(entry + 0xac) = *(f32 *)(cur + 0xac);
        *(f32 *)(entry + 0xb0) = *(f32 *)(cur + 0xb0);

        *(s8 *)(entry + 0xc) = *(s8 *)(cur + 0xc);

        *(f32 *)(entry + 0x0) = *(f32 *)(cur + 0x0);
        *(f32 *)(entry + 0x4) = *(f32 *)(cur + 0x4);

        text_gradient_update_span((Range *)entry);

        if (*(u8 *)(entry + 0xc) != 0) {
            s32 i;
            f32 *src1 = (f32 *)(cur + 0x10);
            f32 *dst1 = (f32 *)(entry + 0x10);
            for (i = 0; i < 4; i++) {
                dst1[0] = src1[0];
                dst1[1] = src1[1];
                dst1[2] = src1[2];
                src1 += 3;
                dst1 += 3;
            }

            f32 *src2 = (f32 *)(cur + 0x40);
            f32 *dst2 = (f32 *)(entry + 0x40);
            for (i = 0; i < 2; i++) {
                dst2[0] = src2[0];
                dst2[1] = src2[1];
                dst2[2] = src2[2];
                src2 += 3;
                dst2 += 3;
            }
        }

        {
            s32 sub_idx = *(s32 *)(cur + 0x9c);
            u8 *gp_base = g_text_manager;
            u8 *target_obj = *(u8 **)(gp_base + sub_idx * 4 + 0xc);
            if (*(u8 *)(cur + 0xc) != 0 || *(f32 *)(cur + 0xa8) != 0.0f) {
                *(u8 *)(target_obj + 0x18af4) = 1;
            }
        }

        *(s8 *)(entry + 0xb4) = *(s8 *)(cur + 0xb4);
        *(f32 *)(entry + 0xb8) = *(f32 *)(cur + 0xb8);
        *(f32 *)(entry + 0xbc) = *(f32 *)(cur + 0xbc);
        *(f32 *)(entry + 0xc0) = *(f32 *)(cur + 0xc0);
    } else if (mode == 1) {
        s32 idx = *(s32 *)(mgr + 0xd8);
        u8 *target = *(u8 **)(mgr + idx * 4 + 0xc);
        u8 old_flag;

        *(f32 *)(mgr + 0xa8) = x;
        *(f32 *)(mgr + 0xac) = y;

        old_flag = *(u8 *)(target + 0x18af4);
        if (*(u8 *)(mgr + 0x48) != 0 || *(f32 *)(mgr + 0xe4) != 0.0f) {
            *(u8 *)(target + 0x18af4) = 1;
        }

        text_batch_begin((u32)target, 0x70000000);
        text_render_string((u32)target, mgr + 0x3c, text);
        {
            u32 stack_val;
            s32 ret = text_batch_end((u32)target, &stack_val);
            *(u8 *)(target + 0x18af4) = old_flag;
            if (ret != 0) {
                gs_ot_add_copy(stack_val, ret);
            }
        }
    }
}
