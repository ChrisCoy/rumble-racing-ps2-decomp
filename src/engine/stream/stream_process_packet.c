/* @orig func_001237B0 0x001237B0 */
#include "ps2types.h"

// Forward declaration / callee
extern void stream_buf_return_free(void *node); /* func_001234C0 */

// Structure representing each element of the array at D_001EF9E0 (stride 0xD8 = 216 bytes)
struct TrackObject {
    s32 state;          // 0x00
    s32 unk_04;         // 0x04
    s32 cur_val;        // 0x08
    s32 target_val;     // 0x0c
    u8 flag_10;         // 0x10
    u8 flag_11;         // 0x11
    s16 timer_12;       // 0x12
    u8 pad_14[0x14];    // 0x14 - 0x27
    s32 config_28;      // 0x28
    u8 pad_2c[0xa8];    // 0x2c - 0xd3
    u8 mode_d4;         // 0xd4
    u8 pad_d5[3];       // 0xd5 - 0xd7
};
_Static_assert(sizeof(struct TrackObject) == 0xD8, "TrackObject size");
_Static_assert(__builtin_offsetof(struct TrackObject, mode_d4) == 0xD4, "mode_d4 offset");

struct PacketHeader {
    u8 pad_00[4];
    s32 val_04;         // 0x04
    u8 pad_08[0x38];    // 0x08 - 0x3f
    s32 magic_40;       // 0x40
    u8 pad_44[8];       // 0x44 - 0x4b
    s32 data_4c;        // 0x4c
};

// Global variables (relative to GP / absolute addresses in BSS)
extern s32 D_001EF9DC;                  // -0x1d14($gp)
extern struct TrackObject D_001EF9E0[]; // -0x1d10($gp)
extern u8 D_001EF9D5;                   // -0x1d1b($gp)
extern struct PacketHeader *D_001EFBB8; // -0x1b38($gp)
extern s32 D_001EF9C8;                  // -0x1d28($gp)
extern s8 D_001EFBB7;                   // -0x1b39($gp)
extern struct PacketHeader *D_001EFCC0[]; // -0x1a30($gp)
extern s32 D_001EF650;                  // -0x20a0($gp)

/*
 * func_001237B0:
 * Processes track packet updates against the active indexed object.
 * Checks validation headers, updates progress/timers, and enqueues or drops
 * the incoming packet buffer.
 */
void stream_process_packet(s32 param_1, s32 param_2) {
    struct TrackObject *obj;
    s32 status;
    s32 handled;

    obj = &D_001EF9E0[D_001EF9DC];
    if (obj->state < 0) {
        D_001EF9D5 = 0;
        return;
    }

    if (param_2 == 0) {
        if (param_1 == 0x6000) {
            status = 0;
        } else {
            status = 5;
        }
    } else {
        status = 5;
    }

    if (obj->cur_val == D_001EFBB8->val_04) {
        if (obj->unk_04 == param_1 + obj->cur_val) {
            obj->flag_10 = 1;
            status = 0;
        }
    } else {
        status = 0xdead;
    }

    if (status != 0) {
        stream_buf_return_free(D_001EFBB8);
        D_001EF9C8++;
        D_001EFBB8 = NULL;
        D_001EF9D5 = 0;
        return;
    }

    obj->cur_val += param_1;

    if (obj->timer_12 > 0) {
        obj->timer_12--;
        if (obj->timer_12 == 0) {
            obj->timer_12 = -1;
            obj->flag_10 = 1;
        }
    }

    handled = 0;
    if (D_001EFBB8->magic_40 == 0x53575652) { // "SWVR"
        if (obj->target_val == -1) {
            obj->config_28 = D_001EFBB8->data_4c;
        } else if (obj->flag_11 != 0) {
            obj->flag_10 = 1;
            stream_buf_return_free(D_001EFBB8);
            handled = 1;
        } else {
            obj->flag_11 = 1;
        }
    }

    if (obj->flag_10 != 0) {
        if (obj->mode_d4 == 0) {
            obj->mode_d4 = 2;
        } else if (obj->mode_d4 == 1) {
            obj->mode_d4 = 3;
        } else if (obj->mode_d4 == 5) {
            obj->mode_d4 = 6;
        }
    }

    if (handled == 0) {
        D_001EFCC0[D_001EFBB7] = D_001EFBB8;
        D_001EFBB7++;
        if ((s32)D_001EFBB7 == D_001EF650) {
            D_001EFBB7 = 0;
        }
    }

    D_001EF9C8 = 0;
    D_001EFBB8 = NULL;
    D_001EF9D5 = 0;
}
