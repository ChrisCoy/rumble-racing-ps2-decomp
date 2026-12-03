/* @orig func_0012B280 0x0012B280 */
#include "ps2types.h"
#include "engine/graphics/text.h"

/*
 * Disassembly note: the R5900 prologue/epilogue use 128-bit moves the stock disassembler misreads:
 * sq/lq of $ra, $s1, $s0 at 0x20 / 0x10 / 0x00($sp), and `move $s0/$s1, $zero` as qfsrv.
 */
extern TextManager *g_text_manager; /* D_001E9AB0 */
extern void text_font_destroy(void *item); /* func_00129070 */
extern void text_palettes_free(TextManager *mgr); /* func_00128FD0 */
extern void heap_free(void *sub); /* func_00121230 */

/**
 * text_manager_shutdown - undo text_manager_init: destroy every non-NULL font slot, release the three palette
 * blocks (text_palettes_free) and heap_free the queue pool. Callers: 00165780, 001CFF60.
 * @orig func_0012B280
 */
void text_manager_shutdown(void) {
    s32 i;
    for (i = 0; i < TEXT_FONT_SLOTS; i++) {
        void *item = g_text_manager->fonts[i];
        if (item != NULL) {
            text_font_destroy(item);
        }
    }
    text_palettes_free(g_text_manager);
    heap_free(g_text_manager->queues);
}
