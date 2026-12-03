/* @orig func_0016C590 0x0016C590 */
#include "ps2types.h"
#include "engine/resource/res.h"

extern s32 res_exists(ResNode *target);
extern ResNode *res_find(u32 tag, u32 param);
extern void res_remove(ResNode *node);
extern void res_list_append(ResNode *node);
extern u32 g_res_reloc_base; /* g_res_reloc_base, gp+0xAE4 */

/**
 * RR_HandleRPNS - handler of an 'RPNS' chunk: replace any kept resource with the same tag and param, queue this node, and set the
 * relocation base used by res_dispatch_chunks (g_res_reloc_base = the chunk's first word).
 * @orig func_0016C590
 */
void RR_HandleRPNS(ResNode *node)
{
    if (res_exists(node) != 0) {
        ResNode *found = res_find(node->tag, node->param);
        res_remove(found);
    }
    res_list_append(node);
    g_res_reloc_base = node->data;
}
