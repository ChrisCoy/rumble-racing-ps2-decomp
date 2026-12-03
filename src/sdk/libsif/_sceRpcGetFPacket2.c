/* @orig func_0010C040 0x0010C040 */
#include "ps2types.h"

typedef struct RpcPacketRing {
    u8 pad_00[0x1c];
    u8 *packets;
    s32 count;
} RpcPacketRing;

extern void *_sceRpcGetFPacket(RpcPacketRing *ring);

/* Returns the packet at index in the RPC packet ring, or allocates one via func_0010C010 if out of range. */
void *_sceRpcGetFPacket2(RpcPacketRing *ring, s32 index) {
    if (index >= 0 && index < ring->count) {
        return ring->packets + (index << 6);
    }
    return _sceRpcGetFPacket(ring);
}
