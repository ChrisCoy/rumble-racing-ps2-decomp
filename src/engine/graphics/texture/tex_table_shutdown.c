/* @orig func_00164400 0x00164400 */
#include "ps2types.h"

extern void tex_bank_free(void *bank); /* func_00128590 */
extern void heap_free(void *ptr); /* func_00121230 */

typedef struct TexTable {
    void **slots;         /* 0x00: array of count 8-byte TexSlot entries */
    s32 count;            /* 0x04 */
} TexTable;

extern TexTable *g_tex_table; /* D_001EAC04 */

/**
 * tex_table_shutdown - free every loaded TexBank in g_tex_table and release the slot array.
 *
 * Caller: func_00165780.
 * @orig func_00164400
 */
void tex_table_shutdown(void)
{
    s32 i;
    for (i = 0; i < g_tex_table->count; i++) {
        void **slot = (void **)((u8 *)g_tex_table->slots + i * 8);
        if (*slot != NULL) {
            tex_bank_free(*slot);
            *slot = NULL;
        }
    }
    heap_free(g_tex_table->slots);
    g_tex_table->slots = NULL;
}
