/* @orig func_00129E00 0x00129E00 */
#include "ps2types.h"
#include "engine/graphics/text.h"

/**
 * text_batch_end - close the packet opened by text_batch_begin.
 * Returns 0 when nothing was added (batch_count == 0). Otherwise pads the cursor to a quadword, writes
 * DIRECT(qwc - 1) (0x50000000 | ...) into the header word, patches the pending GIF tag's NLOOP with batch_count,
 * stores the packet's start address in *out_start and returns its size in quadwords (qwc).
 * Callers hand both values to gs_ot_add_copy.
 * @orig func_00129E00
 */
s32 text_batch_end(TextFont *font, u32 *out_start) {
    s32 active = font->batch_count;
    if (active == 0) {
        return 0;
    }
    u8 *cur = font->packet_cursor;
    if (((u32)cur & 0xf) != 0) {
        font->packet_cursor = cur + 8;
        *(u64 *)cur = 0;
    }
    u8 *end = font->packet_cursor;
    u8 *start = font->packet_base;
    u32 *header = font->packet_header;
    u32 qwc = (u32)(end - start) >> 4;
    header[3] = (qwc - 1) | 0x50000000;
    u32 val = font->batch_count;
    u16 *flag_ptr = (u16 *)font->gif_nloop;
    *flag_ptr = (*flag_ptr & 0x8000) | (val & 0x7fff);
    *out_start = (u32)font->packet_base;
    return (s32)qwc;
}
