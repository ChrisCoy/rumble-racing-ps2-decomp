/* @orig func_001A7270 0x001A7270 */
#include "ps2types.h"
#include "engine/resource/res.h"

typedef struct {
    u32 data;             /* 0x00 ResNode.data */
    u8 pad_04[0x1C];
    s32 slot;             /* 0x20 ResNode.param (signed load matches codegen) */
} MaskResNode;
_Static_assert(__builtin_offsetof(MaskResNode, slot) == __builtin_offsetof(ResNode, param), "MaskResNode.slot");

typedef struct {
    u8 pad_00[0x164];
    u32 masks[1];         /* 0x164 */
} UiMaskTable;

extern UiMaskTable *D_001F28FC;

/**
 * RR_HandleMask - register a 'Mask' resource payload in the frontend state's mask table.
 *
 * Called by res_dispatch_chunks for RES_TAG_MASK. Stores node->data at slot node->param.
 * @orig func_001A7270
 */
void RR_HandleMask(MaskResNode *node) {
    u32 data = node->data;
    s32 slot = node->slot;
    D_001F28FC->masks[slot] = data;
}
