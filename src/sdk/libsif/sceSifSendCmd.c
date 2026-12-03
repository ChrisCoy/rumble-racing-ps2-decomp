/* @orig func_0010BB10 0x0010BB10 */
#include "ps2types.h"

extern s32 _sceSifSendCmd(u32 cmd, s32 flag, void *pkt, u32 pktsize, void *src, void *dest, u32 size);

s32 sceSifSendCmd(u32 cmd, void *pkt, u32 pktsize, void *src, void *dest, u32 size)
{
    return _sceSifSendCmd(cmd, 0, pkt, pktsize, src, dest, size);
}
