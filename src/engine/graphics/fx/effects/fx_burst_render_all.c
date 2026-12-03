#include "ps2types.h"

struct FxBurstNode {
    struct FxBurstNode *next;
};

extern struct FxBurstNode *D_00001AC4;
extern void fx_burst_submit_pass(struct FxBurstNode *node);

/*
 * fx_burst_render_all (@orig func_001A9DB0)
 *
 * Renders every active burst FX instance on the list at gp+0x1AC4.
 */
void fx_burst_render_all(void)
{
    struct FxBurstNode *node = D_00001AC4;
    while (node != (struct FxBurstNode *)0) {
        fx_burst_submit_pass(node);
        node = node->next;
    }
}
