/* @orig func_0012B0F0 0x0012B0F0 */
#include "ps2types.h"
#include "engine/graphics/text.h"

extern TextManager *g_text_manager;

/**
 * text_clear_queues - empty every font's text queue.
 * The pool at manager + 0x34 holds 10 groups of 0x1C404 bytes; each group's queued-entry count sits at +0x1C400.
 * One loop pass clears two groups (the first at +0x1C400, the second at +0x38804 = 0x1C404 + 0x1C400).
 * @orig func_0012B0F0
 */
void text_clear_queues(void) {
    TextQueue *queue = g_text_manager->queues;

    for (s32 i = 0; i < TEXT_FONT_SLOTS; i += 2) {
        queue[0].count = 0;
        queue[1].count = 0;
        queue += 2;
    }
}
