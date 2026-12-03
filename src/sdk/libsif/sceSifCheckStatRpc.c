/* @orig func_0010C7B0 0x0010C7B0 */
#include "ps2types.h"

typedef struct SifRpcData {
    u8 pad00[0x10];
    u32 flags;
    u8 pad14[0x04];
    u32 id;
} SifRpcData;

typedef struct SifRpcClientData {
    SifRpcData *pkt;
    u32 id;
} SifRpcClientData;

/* Checks if an SIF RPC client's active packet is still pending. */
s32 sceSifCheckStatRpc(SifRpcClientData *client) {
    SifRpcData *pkt = client->pkt;

    if (pkt != 0 && client->id == pkt->id && (pkt->flags & 1) != 0) {
        return 1;
    }
    return 0;
}
