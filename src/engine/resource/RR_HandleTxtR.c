/* @orig func_001A73E0 0x001A73E0 */
#include "ps2types.h"
#include "engine/resource/res.h"

typedef struct UiStringEntry {
    s32 id;
    char *text;
} UiStringEntry;

typedef struct UiStringState {
    u8 pad_000[0x444];
    u16 total_len;             /* 0x444 */
    u8 pad_446[2];
    char *buffer;              /* 0x448 */
    s32 count;                 /* 0x44C */
    UiStringEntry *entries;    /* 0x450 */
} UiStringState;

extern UiStringState *D_001F28FC;
extern void *heap_alloc(s32 size, s32 align, s32 flags); /* func_00120E60 */

/**
 * RR_HandleTxtR - parse a 'TxtR' localisation string buffer into D_001F28FC's string table.
 *
 * Called by res_dispatch_chunks for RES_TAG_TXTR. Counts NUL-terminated entries across
 * node->param2 bytes (read as u16 at offset 0x24 for matching lhu codegen), allocates an
 * array of (id, text) pairs, and parses each "<decimal-id> <string>\0" record for ui_string_get.
 * @orig func_001A73E0
 */
void RR_HandleTxtR(u32 *node)
{
    UiStringState *state = D_001F28FC;
    s32 count;
    s32 offset;
    s32 index;
    s32 id;
    char *buf;
    u16 total_len;

    state->buffer = (char *)*node;
    state->total_len = *(u16 *)((u8 *)node + __builtin_offsetof(ResNode, param2));

    total_len = state->total_len;
    count = 0;
    offset = 0;
    while (offset < total_len) {
        while (state->buffer[offset++] != '\0') {
        }
        count++;
    }

    state->count = count;
    state->entries = NULL;
    state->entries = (UiStringEntry *)heap_alloc(count * 8, 2, 0x10);

    total_len = state->total_len;
    offset = 0;
    index = 0;
    while (offset < total_len) {
        buf = state->buffer;
        char *p = &buf[offset];
        id = 0;
        while (*p != ' ') {
            u8 ch = buf[offset++];
            p++;
            id = id * 10 + (ch - '0');
            if (offset >= state->total_len) {
                break;
            }
        }
        state->entries[index].id = id;
        state->entries[index].text = &state->buffer[offset + 1];
        while (state->buffer[offset++] != '\0') {
        }
        index++;
    }
}
