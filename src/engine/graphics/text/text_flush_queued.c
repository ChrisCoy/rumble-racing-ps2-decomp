/* @orig func_0012B700 0x0012B700 */
#include "ps2types.h"
#include "engine/graphics/text.h"

/**
 * text_flush_queued - render every string queued by text_draw (immediate mode 0).
 * For each of the 10 font slots that holds a font: start its batch (func_001290F0), draw each queued entry
 * (0x1C4 bytes; group at manager + 0x34 + slot * 0x1C404) with text_render_string, close the batch
 * (func_00129E00 returns its quadword count and address) and submit it with func_0012C340.
 * Finally text_clear_queues empties all queues.
 * @orig func_0012B700
 */

extern void text_batch_begin(s32 arg0, u32 arg1); /* func_001290F0 */
extern void text_render_string(s32 arg0, s32 arg1, s32 arg2);
extern s32 text_batch_end(s32 arg0, void *arg1); /* func_00129E00 */
extern void text_clear_queues(void);
extern void gs_ot_add_copy(u32 arg0, s32 arg1); /* func_0012C340 */

extern TextManager *g_text_manager;

void text_flush_queued(void) {
    s32 i;
    s32 font_off = 0;
    s32 group_off = 0;

    for (i = 0; i < TEXT_FONT_SLOTS; i++) {
        TextManager *mgr = g_text_manager;
        s32 font = *(s32 *)((u8 *)mgr + font_off + TEXT_FONTS_OFFSET);

        if (font != 0) {
            s32 group = (s32)mgr->queues + group_off;
            s32 queued = ((TextQueue *)group)->count;

            text_batch_begin(font, 0);

            while (queued != 0) {
                text_render_string(font, group, 0);
                queued--;
                group += sizeof(TextState);
            }

            {
                u32 stackVal;
                s32 qwc = text_batch_end(font, &stackVal);
                if (qwc != 0) {
                    gs_ot_add_copy(stackVal, qwc);
                }
            }

            *(u8 *)(font + TEXT_FONT_BATCH_STATE) = 0;
        }

        group_off += sizeof(TextQueue);
        font_off += 4;
    }

    text_clear_queues();
}
