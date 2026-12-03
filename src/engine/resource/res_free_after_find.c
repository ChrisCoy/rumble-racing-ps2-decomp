/* @orig func_00127E20 0x00127E20 */
#include "ps2types.h"
#include "engine/resource/res.h"

/* The original reaches its callee with a frameless tail jump (`j`); the build disables sibling calls
   globally, so enable them here: callees then run at the original stack depth. */
#pragma GCC optimize ("optimize-sibling-calls")
extern ResNode *D_FFFFEAA0; /* head of the kept-resource list (gp-0x1560) */
extern void heap_free(ResNode *target, ResNode *node);

/**
 * res_free_after_find - look for a kept resource with the target's tag and param, then tail-call heap_free(target, node).
 * heap_free only looks at its first argument, so this frees `target`; the search result is passed along but unused (the original
 * code, kept). Caller: RR_HandleCnet.
 * @orig func_00127E20
 */
void res_free_after_find(ResNode *target) {
    ResNode *node = D_FFFFEAA0;
    while (node != NULL) {
        if (node->tag == target->tag && node->param == target->param) {
            break;
        }
        node = node->next;
    }
    heap_free(target, node);
}
