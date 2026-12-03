/* @orig func_00164370 0x00164370 */
#include "ps2types.h"

typedef struct TexTable {
    void *slots;          /* 0x00: array of count 8-byte TexSlot entries */
    s32 count;            /* 0x04 */
} TexTable;

extern TexTable *g_tex_table; /* D_001EAC04 */

extern void *heap_alloc(s32 size, s32 mode, s32 align); /* func_00120E60 */
extern void tex_table_set_flag(u8 value); /* func_00164490 */

/**
 * tex_table_init - allocate and zero `count` 8-byte TexSlot entries in g_tex_table.
 *
 * Caller: func_00165260.
 * @orig func_00164370
 */
void tex_table_init(s32 count) {
    s32 i;
    u32 *slot;

    g_tex_table->slots = heap_alloc(count << 3, 2, 0x10);
    g_tex_table->count = count;

    if (count > 0) {
        for (i = 0; i < count; i++) {
            slot = (u32 *)((u8 *)g_tex_table->slots + i * 8);
            slot[0] = 0;
            slot[1] = 0;
        }
    }

    tex_table_set_flag(0);
}
