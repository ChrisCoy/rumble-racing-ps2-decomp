/* @orig func_001272E0 0x001272E0 */
#include "ps2types.h"
#include "engine/resource/res.h"

extern void res_list_append(ResNode *node); /* func_00127B10 */
extern u8 *res_chunk_data(u8 *base, u32 size, u32 id, u32 type); /* func_00127D30 */
extern u8 *res_chunk_find(u8 *base, u32 size, u32 id, u32 type); /* func_00127DC0 */
extern u32 math_rand_next_b(void); /* func_00127E70 */

extern s32 D_001F0180;
extern s32 D_001F0184;

typedef struct CfunItem {
    s32 unk00;
    s32 period;
    s32 timer;
    s32 target1;
    s32 target2;
} CfunItem;

typedef struct CfunHeader {
    s32 tag;
    s32 data_size;
    s32 type;
    CfunItem items[1];
} CfunHeader;

/**
 * RR_HandleCfun - keep a 'Cfun' resource node, locate its 'tFUN' and 'tEXT' sub-chunks, and fix up entries.
 *
 * Called by res_dispatch_chunks for RES_TAG_CFUN. Records the item table/count in D_001F0180/D_001F0184,
 * scales each entry's period by 20 (randomising initial timer for positive periods), and relocates
 * target1/target2 relative to the 'tEXT' sub-chunk base.
 * @orig func_001272E0
 */
void RR_HandleCfun(ResNode *node) {
    CfunHeader *cfun;
    u8 *text_base;
    s32 count;
    CfunItem *item;

    res_list_append(node);

    cfun = (CfunHeader *)res_chunk_find((u8 *)node->data, node->param2, RES_SUB_TFUN, node->param);
    text_base = res_chunk_data((u8 *)node->data, node->param2, RES_SUB_TEXT, node->param);

    count = (s32)((u32)(cfun->data_size - 0xC) / 0x14);
    item = cfun->items;
    D_001F0184 = count;
    D_001F0180 = (s32)item;

    while (count > 0) {
        item->period = item->period * 20;
        if (item->period < 0) {
            item->period = -item->period;
            item->timer = item->period;
        } else {
            item->timer = (s32)(math_rand_next_b() % (u32)item->period);
        }
        count--;
        item->target1 += (s32)text_base;
        item->target2 += (s32)text_base;
        item++;
    }
}
