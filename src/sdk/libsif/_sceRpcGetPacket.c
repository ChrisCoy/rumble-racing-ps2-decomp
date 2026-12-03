/* @orig func_0010BF48 0x0010BF48 */
#include "ps2types.h"

/*
 * Structure representing an RPC packet entry (size 0x40 / 64 bytes).
 */
struct sceRpcPacket {
    u8 pad0[0x10];
    u32 flags;        /* 0x10 */
    void *packet_self;/* 0x14 */
    s32 id;           /* 0x18 */
    u8 pad1[0x24];
};

/*
 * Structure representing an RPC packet pool / manager.
 */
struct sceRpcPacketPool {
    s32 next_id;                 /* 0x00 */
    struct sceRpcPacket *pool;   /* 0x04 */
    s32 count;                   /* 0x08 */
};

/*
 * _sceRpcGetPacket (0x0010BF48)
 *
 * Disables interrupts, searches the packet pool for an available packet
 * ((flags & 1) == 0), initializes its metadata, updates next_id,
 * re-enables interrupts, and returns a pointer to the allocated packet.
 * If no packet is available, re-enables interrupts and returns NULL.
 */
struct sceRpcPacket *_sceRpcGetPacket(struct sceRpcPacketPool *pool) {
    struct sceRpcPacket *pkt;
    s32 count;
    s32 i;
    u32 status;

    pkt = pool->pool;
    count = pool->count;

    /*
     * Disable interrupts with DI / SYNC.P loop until EDI bit (0x10000) of Status register is cleared.
     * Note: 0x42000039 is '.word 0x42000039', 0x42000038 is '.word 0x42000038'.
     */
    do {
        __asm__ volatile(".word 0x42000039");
        __asm__ volatile(".word 0x0000040f");
        __asm__ volatile("mfc0 %0, $12" : "=r"(status));
    } while (status & 0x10000);

    for (i = 0; i < count; i++, pkt++) {
        if ((pkt->flags & 1) == 0) {
            s32 id;

            pkt->flags = (i << 16) | 5;
            id = pool->next_id + 1;
            pool->next_id = id;
            if (id == 1) {
                pool->next_id = id + 1;
                id = 1;
            }
            pkt->id = id;
            pkt->packet_self = pkt;

            __asm__ volatile(".word 0x42000038");
            return pkt;
        }
    }

    __asm__ volatile(".word 0x42000038");
    return (struct sceRpcPacket *)0;
}
