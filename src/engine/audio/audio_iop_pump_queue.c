/* @orig func_001B63E0 0x001B63E0 */
#include "ps2types.h"

struct Entry {
    u8 pad0[0x10];
    u32 field_10;
    u32 size;
    u8 pad18[4];
    u8 status;
    u8 type;
    u8 pad1E[2];
    u32 addr;
    u8 pad24[0x1C];
};

extern s32 D_001F4010;
extern s32 D_001F4018;
extern s32 D_001F4028;
extern s32 D_001F402C;
extern s32 D_001F4030;
extern s32 D_001F4034;
extern s32 D_001F4038;
extern s32 D_001F403C;
extern s32 D_001F4040;
extern s32 D_001F4044;
extern s32 D_001F4048;
extern u32 D_001F404C;
extern u32 D_001F4050;
extern u32 D_001F4054;
extern u32 D_001F4058;
extern u8 D_001ED110[];
extern struct Entry D_001F4800[];

extern void iop_sif_send_cmd_sync(u32, struct Entry *, u32, u32, u32, u32, u32, u32);
extern void audio_iop_alloc_stream_rings(void);

/*
 * Scans a ring of 8 DMA/buffer queue entries for an active request (status == 1),
 * aligns its size, assigns memory or buffer offsets based on type, updates status to 2,
 * and dispatches the request via func_001A7A20.
 */
void audio_iop_pump_queue(u32 param_1) {
    s32 i;
    struct Entry *entry;
    u32 size;
    u32 alignedSize;
    u32 uVar2;
    u32 addr;
    u8 type;

    if (D_001F4010 == 0) {
        return;
    }

    entry = &D_001F4800[D_001F4018];
    for (i = 0; i < 8; i++) {
        D_001F4018++;
        if (D_001F4018 == 8) {
            D_001F4018 = 0;
        }

        if (entry->status == 1) {
            break;
        }

        if (D_001F4018 == 0) {
            entry = &D_001F4800[0];
        } else {
            entry++;
        }
    }

    if (i == 8) {
        return;
    }

    size = entry->size;
    uVar2 = D_001F404C;
    addr = 0;

    if (size != 0) {
        if ((size & 0xF) != 0) {
            size += 0x10 - (size & 0xF);
        }

        alignedSize = size;
        if ((size & 0x3F) != 0) {
            alignedSize = size + (0x40 - (size & 0x3F));
        }

        type = D_001ED110[entry->type];
        if (type == 4) {
            if (D_001F4048 == 0) {
                audio_iop_alloc_stream_rings();
            }
            addr = D_001F4048 + (D_001F4044 * 0x6000);
            D_001F4044++;
            if (D_001F4044 == 3) {
                D_001F4044 = 0;
            }
            D_001F4040++;
            uVar2 = D_001F404C;
        } else if (type == 3) {
            if (D_001F403C == 0) {
                audio_iop_alloc_stream_rings();
            }
            addr = D_001F403C + (D_001F4038 * 0x6000);
            D_001F4038++;
            if (D_001F4038 == 4) {
                D_001F4038 = 0;
            }
            D_001F4034++;
            uVar2 = D_001F404C;
        } else if (type == 2) {
            if (D_001F4030 == 0) {
                audio_iop_alloc_stream_rings();
            }
            addr = D_001F4030 + (D_001F402C * 0x6000);
            D_001F402C++;
            if (D_001F402C == 10) {
                D_001F402C = 0;
            }
            D_001F4028++;
            uVar2 = D_001F404C;
        } else {
            uVar2 = alignedSize;
            addr = D_001F4054;
            if (type != 0) {
                if (type != 1) {
                    return;
                }
                D_001F4050 += alignedSize;
                addr = (D_001F4054 + D_001F4058) - D_001F4050;
                uVar2 = D_001F404C;
            }
        }
    }

    D_001F404C = uVar2;
    entry->status = 2;
    entry->addr = addr;

    iop_sif_send_cmd_sync(0, entry, 0x40, entry->field_10, addr, size, 0, param_1);
}
