/* @orig func_00127B50 0x00127B50 */
#include "ps2types.h"
#include "engine/resource/res.h"

extern ResNode *D_ffffeaa0; /* head of the kept-resource list (gp-0x1560) */

/**
 * res_exists - is there a kept resource with the same tag and param as `target`?
 * Walks the kept-resource list from its head. Callers: RR_HandleRPNS, RR_HandleCnet.
 * @orig func_00127B50
 */
s32 res_exists(ResNode *target) {
    ResNode *node = D_ffffeaa0;
    while (node != 0) {
        if (node->tag == target->tag && node->param == target->param) {
            break;
        }
        node = node->next;
    }
    return node != 0;
}
