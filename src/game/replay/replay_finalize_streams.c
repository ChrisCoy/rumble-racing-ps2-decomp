/* @orig func_001C7BE0 0x001C7BE0 */
#include "ps2types.h"

/* Globals accessed via $gp */
extern void *D_001F21C0;
extern void *D_001F4D30;

struct SubData {
    s8 pad0[8];
    /* 0x08 */ s32 unk8;
    s8 padc[0x20];
    /* 0x2c */ s32 unk2c;
};

struct StreamData {
    /* 0x00 */ s8 count;
    s8 pad1[0x17];
    /* 0x18 */ u8 *ptrs[1];
    /* 0x24 at offset */
};

/*
 * Advances pointers and clears flags in the global stream data buffer
 * if the controller/state flags allow it.
 */
void replay_finalize_streams(void)
{
    struct SubData *sub = (struct SubData *)D_001F21C0;
    struct StreamData *stream;
    s32 i;
    u8 **entry;
    u8 *buf;

    if (sub->unk2c != 0) {
        return;
    }

    if (sub->unk8 == 0) {
        return;
    }

    stream = (struct StreamData *)D_001F4D30;
    if (stream == NULL) {
        return;
    }

    for (i = 0; i < stream->count; i++) {
        entry = (u8 **)((u8 *)D_001F4D30 + i * sizeof(u8 *) + 0x18);
        (*entry)[6] = 0;
        *entry += 6;
    }

    buf = *(u8 **)((u8 *)D_001F4D30 + 0x24);
    buf[3] = 0;
    buf[4] &= 0x0f;
    *(u8 **)((u8 *)D_001F4D30 + 0x24) += 3;
}
