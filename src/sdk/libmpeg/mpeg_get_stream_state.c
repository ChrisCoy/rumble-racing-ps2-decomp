/* @orig func_001075A8 0x001075A8 */
#include "ps2types.h"

u32 mpeg_get_stream_state(u8 *obj)
{
    return **(u32 **)(obj + 0x40);
}
