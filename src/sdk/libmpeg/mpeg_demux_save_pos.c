/* @orig func_001077D0 0x001077D0 */
#include "ps2types.h"

s32 mpeg_demux_save_pos(u8 *obj)
{
    s32 v = *(s32 *)(obj + 8);
    *(s32 *)(obj + 0xc) = v;
    return v;
}
