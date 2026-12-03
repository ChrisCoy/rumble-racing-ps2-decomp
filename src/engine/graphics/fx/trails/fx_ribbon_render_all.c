#include "ps2types.h"

extern void fx_ribbon_render_setup(u8 *view); /* func_001BE750 */
extern void fx_ribbon_flush_render_state(void);
extern void fx_ribbon_build_and_submit(void *ribbon);

struct FxRibbonMgr {
    u8 pad0[8];
    u8 *cur_buf;  /* +0x08 */
    s32 count;    /* +0x0c */
};

extern struct FxRibbonMgr *D_001ED8E8;

struct FxRibbonNode {
    u8 pad0[0x2c0];
    struct FxRibbonNode *next; /* +0x2c0 */
};

/*
 * fx_ribbon_render_all (@orig func_001BF100)
 *
 * Renders all active ribbon trails in the current double buffer: sets up
 * GS/matrix state via fx_ribbon_render_setup, draws each ribbon on the
 * +0x57E40 list via func_001BEC10, and finishes with func_001BEB40.
 */
void fx_ribbon_render_all(u32 view)
{
    struct FxRibbonMgr *mgr = D_001ED8E8;

    if (mgr->count != 0) {
        struct FxRibbonNode *node;

        fx_ribbon_render_setup((u8 *)view);

        node = *(struct FxRibbonNode **)(mgr->cur_buf + 0x57E40);
        while (node != NULL) {
            fx_ribbon_build_and_submit(node);
            node = node->next;
        }

        fx_ribbon_flush_render_state();
    }
}
