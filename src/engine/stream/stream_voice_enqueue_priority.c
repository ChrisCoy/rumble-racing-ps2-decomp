/* @orig func_00125420 0x00125420 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern void stream_speech_abort(void);

/*
 * Global variables referenced via $gp offsets:
 * 0x00125438: lw   $a0, -0x1d14($gp)  -> D_001EF9DC
 * 0x0012543C: addiu $v0, $gp, -0x1d10 -> &D_001EF9E0
 * 0x00125474: lbu  $v0, -0x1d2c($gp)  -> D_001EF9C4
 * 0x0012548C: lbu  $v0, 0x0af4($gp)   -> D_001F21E4
 */
extern s32 D_001EF9DC;
extern u8 D_001EF9C4;
extern u8 D_001F21E4;

struct QueueEntry {
    s16 unk34;
    u8 unk36;
    u8 pad37;
    u32 unk38;
    u32 unk3c;
};

struct QueueHeader {
    u8 pad0[0x30];
    s16 count;       /* offset 0x30 */
    s16 head;        /* offset 0x32 */
    struct QueueEntry entries[8]; /* each entry is 12 (0xc) bytes, offset starts at 0x34 */
    u8 pad94[0xD8 - 0x94];
};
_Static_assert(sizeof(struct QueueEntry) == 0xC, "QueueEntry size");
_Static_assert(sizeof(struct QueueHeader) == 0xD8, "QueueHeader size");

extern struct QueueHeader D_001EF9E0[];

/*
 * func_00125420:
 * Enqueues an item (param_1, param_2) into a circular queue structure
 * selected by D_001EF9DC, under certain state flags / capacity conditions.
 *
 * $a0: param_1 (s16 / u16)
 * $a1: param_2 (u32)
 * $a2: param_3 (s32)
 * Returns 1 on success, 0 on failure / full.
 */
s32 stream_voice_enqueue_priority(s16 param_1, u32 param_2, s32 param_3) {
    struct QueueHeader *q;
    s32 idx;

    /*
     * Array index calculation:
     * v1 = a0 << 3 (8)
     * a0 = v1 + a0 (9)
     * v1 = a0 << 2 (36)
     * v1 = v1 - a0 (27)
     * v1 = v1 << 3 (216 = 0xd8)
     * q = (struct QueueHeader *)((u8 *)&D_001EF9E0 + D_001EF9DC * 216);
     */
    q = &D_001EF9E0[D_001EF9DC];

    if (param_3 == 0) {
        if (q->count > 0) {
            return 0;
        }
        if ((D_001EF9C4 & 0x70) != 0) {
            return 0;
        }
    }

    if (D_001F21E4 >= 5) {
        return 0;
    }

    if (param_3 == 0 || q->count <= 0) {
        idx = (q->head + q->count) & 7;

        q->entries[idx].unk34 = param_1;
        q->entries[idx].unk36 = 1;
        q->entries[idx].unk3c = 0;
        q->entries[idx].unk38 = param_2;
        q->count++;
        return 1;
    }

    stream_speech_abort();

    idx = q->head - 1;
    if (idx < 0) {
        idx = 7;
    }

    q->entries[idx].unk34 = param_1;
    q->entries[idx].unk36 = 1;
    q->entries[idx].unk3c = 0;
    q->entries[idx].unk38 = param_2;
    q->head = (s16)idx;

    if (q->count < 8) {
        q->count++;
    }

    return 1;
}
