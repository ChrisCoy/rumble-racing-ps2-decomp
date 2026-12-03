/* @orig func_0012B190 0x0012B190 */
#include "ps2types.h"
#include "engine/graphics/text.h"

typedef struct Range Range;

extern void  text_palettes_init(void *mgr); /* func_00128F30 */
extern void  text_set_immediate_mode(u8 mode);          /* sb $a0, 0x200(g_text_manager) */
extern void *heap_alloc(u32 addr, s32 a1, s32 a2); /* func_00120E60 */
extern void  text_clear_queues(void); /* func_0012B0F0 */
extern void  text_gradient_update_span(Range *range); /* func_0012B080 */

/* Global text-manager object (lw -0x7c40($gp) = 0x1E9AB0). */
extern TextManager *g_text_manager; /* D_001E9AB0 */

/**
 * text_manager_init - reset the global text manager.
 * Sets up the manager's three leading words (func_00128F30; the palette table text_font_create indexes), selects
 * queued mode (+0x200 = 0), allocates the queue pool (10 groups x 0x1C404 bytes = 0x11A828, at +0x34), clears all
 * queues, loads the default draw state at +0x3C (scales 1.0, font slot 0, flags 0, a 512 x 448 rectangle at
 * state +0x64/+0x68) and empties the 10 font slots at +0x0C..+0x33. Counterpart: text_manager_shutdown.
 * @orig func_0012B190
 */
void text_manager_init(void)
{
    TextManager *mgr;
    s32 i;
    s32 offset;

    text_palettes_init(g_text_manager);
    text_set_immediate_mode(0);   /* original passes $a0 = 0 explicitly */

    g_text_manager->queues = (TextQueue *)heap_alloc(sizeof(TextQueue) * TEXT_FONT_SLOTS, 2, 0x10);
    text_clear_queues();

    mgr = g_text_manager;

    mgr->state.advance_scale = 1.0f;
    mgr->state.scale_x = 1.0f;
    mgr->state.scale_y = 1.0f;
    mgr->state.unk_80 = 1.0f;
    mgr->state.aspect = 0.5f;

    mgr->state.font_slot = 0;
    mgr->state.color_index = 0xB;
    mgr->state.wrap_enabled = 0;
    mgr->state.flags = 0;

    mgr->state.area_x = 0;
    mgr->state.area_y = 0;
    mgr->state.area_width = 0x200;
    mgr->state.area_height = 0x1C0;

    mgr->state.fixed_advance = 0;
    mgr->state.fixed_advance_width = 1.0f;
    mgr->state.rotation = 0.0f;
    mgr->state.custom_align_x = 0.5f;
    mgr->state.custom_align_y = 0.5f;

    mgr->state.gradient_mode = 0;
    mgr->state.gradient_start = 0.0f;
    mgr->state.gradient_end = 1.0f;

    text_gradient_update_span((Range *)&mgr->state);

    /* do-while in the original: the slti test is done after the increment but the
     * stores still run on the last pass, so 5 pairs (+0x0C..+0x33) are cleared. */
    offset = 0;
    i = 0;
    do {
        i += 2;
        *(u32 *)((u8 *)g_text_manager + offset + TEXT_FONTS_OFFSET) = 0;
        *(u32 *)((u8 *)g_text_manager + offset + TEXT_FONTS_OFFSET + 4) = 0;
        offset += 8;
    } while (i < 10);
}
