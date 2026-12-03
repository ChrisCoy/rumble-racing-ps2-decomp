/* @orig func_001644F0 0x001644F0 */
#include "ps2types.h"
#include "engine/resource/res.h"

extern u32 txf_load(void *txf);

/**
 * RR_HandleTxf - handler of a 'txf ' chunk: load the texture bank (txf_load frees the node) and store the bank handle in slot
 * node->param (+0x20) of the texture table (g_tex_table, via $gp-0x6AEC).
 * @orig func_001644F0
 */
void RR_HandleTxf(void *txf) {
    s32 index = ((ResNode *)txf)->param;
    u32 handle = txf_load(txf);
    TexSlot *table = *(TexSlot **)GP32(-0x6aec);
    table[index].bank = handle;
}
