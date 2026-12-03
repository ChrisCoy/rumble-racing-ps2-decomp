/* @orig func_0010C010 0x0010C010 */
#include "ps2types.h"

typedef struct {
    u8 pad_00[0x14];
    u8 *base;
    s32 capacity;
    u8 pad_1c[0x08];
    s32 index;
} RpcPacketRing;

/* Allocates the next 0x40-byte packet slot from the RPC packet ring buffer. */
void *_sceRpcGetFPacket(RpcPacketRing *ring) {
    s32 idx = ring->index % ring->capacity;
    ring->index = idx + 1;
    return ring->base + idx * 0x40;
}
