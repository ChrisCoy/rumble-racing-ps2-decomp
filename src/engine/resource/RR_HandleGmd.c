/* @orig func_00160DA0 0x00160DA0 */
#include "ps2types.h"
#include "engine/resource/res.h"

extern void track_gmd_parse_chunks(u32 data, u32 size); /* func_001609C0 */

/**
 * RR_HandleGmd - handler of a 'gmd ' chunk: let func_001609C0 process the data (word 0, byte length at +0x24) and record this node
 * as the current one in the manager the pointer at gp+0x7CC leads to (field +4).
 * @orig func_00160DA0
 */
void RR_HandleGmd(ResNode *ctx)
{
    track_gmd_parse_chunks(ctx->data, ctx->param2);
    ((ResNode **)GP32(0x7CC))[1] = ctx;
}
