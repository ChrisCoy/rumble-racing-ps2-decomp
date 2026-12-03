/* @orig func_00187340 0x00187340 */
#include "ps2types.h"

/*
 * Struct representing an entry in the table located at param_1->entries.
 * Each entry is 8 bytes (param_2 * 8):
 *   +0x00: char *str;
 *   +0x04: s16 width;
 *   +0x06: s16 height;
 */
struct Entry {
    char *text;
    s16 val4;
    s16 val6;
};

struct Context {
    u8 pad[0x0c];
    struct Entry *entries;
};

extern void ui_text_select_font(s32 fontIdx); /* func_001A4C50 */
extern s32 ui_text_draw_wrapped(s32 r, s32 g, s32 b, u32 tag, s32 offsetX, s32 offsetY, s32 width, s32 height, s32 alignment); /* func_001A3EE0 */
extern u32 strlen(char *text); /* func_0011B058 */

/*
 * func_00187340:
 * Parses an optional prefix in format "[-XX]" from text to extract an offset,
 * configures the entry's text pointer and initial dimensions, and iteratively
 * adjusts dimensions using func_001A3EE0 until the width constraints are satisfied.
 */
void frontend_textbox_layout_line(struct Context *ctx, s32 index, char *text) {
    s32 offset;
    s16 val;
    s32 height;
    struct Entry *entry;

    ui_text_select_font(0);

    offset = 0;
    if (text[0] == '[' && text[4] == ']') {
        u8 d1 = (u8)text[3] - '0';
        u8 d0 = (u8)text[2] - '0';
        s32 val10 = (d0 * 10) + d1;
        offset = (text[1] == '-') ? -val10 : val10;
    }

    if (offset != 0) {
        text += 5;
    }

    entry = &ctx->entries[index];
    val = 0xa0;
    entry->text = text;
    entry->val4 = 0xa0;

    height = ui_text_draw_wrapped(0, 0, 0, (u32)text, 0, 0, 0x97, 1000, 1) * 0x10 + 0x14;
    entry->val6 = (s16)height;

    if (text != NULL && strlen(text) >= 10) {
        while (height < ((entry->val4 * 2) / 3)) {
            entry->val4 = val;
            val -= 8;
            entry->val6 = (s16)height;
            height = ui_text_draw_wrapped(0, 0, 0, (u32)text, 0, 0, val - 9, 1000, 1) * 0x10 + 0x14;
        }

        if (offset != 0) {
            val += (s16)offset;
            entry->val4 = val;
            height = ui_text_draw_wrapped(0, 0, 0, (u32)text, 0, 0, val - 9, 1000, 1) * 0x10 + 0x14;
            entry->val6 = (s16)height;
        }
    }
}
