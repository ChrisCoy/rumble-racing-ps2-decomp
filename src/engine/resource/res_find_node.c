/* @orig func_00127CE0 0x00127CE0 */
#include "ps2types.h"
#include "engine/resource/res.h"

extern ResNode *D_FFFFEAA0; /* kept-resource list head ($gp-0x1560) */

/* Searches the kept-resource list for a ResNode matching (tag, param) and returns it, or NULL. */
ResNode *res_find_node(s32 tag, s32 param) {
    ResNode *node;
    for (node = D_FFFFEAA0; node != (ResNode *)0; node = node->next) {
        if ((s32)node->tag == tag && (s32)node->param == param) {
            return node;
        }
    }
    return (ResNode *)0;
}
