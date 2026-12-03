/* @orig func_00127C90 0x00127C90 */
#include "ps2types.h"
#include "engine/resource/res.h"

extern ResNode *D_ffffeaa0; /* head of the kept-resource list (gp-0x1560) */

/**
 * res_find - the kept resource with this tag (+0x1C) and param (+0x20), or NULL. 16 callers.
 * @orig func_00127C90
 */
ResNode *res_find(u32 tag, u32 param) {
    ResNode *node;
    for (node = D_ffffeaa0; node != NULL; node = node->next) {
        if (node->tag == tag && node->param == param) {
            return node;
        }
    }
    return NULL;
}
