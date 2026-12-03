/* @orig func_001077E0 0x001077E0 */
#include "ps2types.h"

void mpeg_demux_restore_pos(u8 *obj)
{
    *(u32 *)(obj + 8) = *(u32 *)(obj + 0xc);
}
