/* @orig func_0015EDA0 0x0015EDA0 */
#include "ps2types.h"

/*
 * Struct representing the elements in the array at offset 0x8c.
 * Size is 26 bytes (0x1a).
 * Index calculation: (idx * 2 + idx) * 4 + idx * 2 = 13 * idx * 2 = 26 * idx.
 */
struct SubItem {
    s16 unk0;       /* offset 0x00 */
    s16 unk2;       /* offset 0x02 */
    u8  flags;      /* offset 0x04 */
    u8  pad5[3];    /* offset 0x05..0x07 */
    u8  values[0x12]; /* offsets 0x08, 0x0c, 0x10, 0x14, 0x18 (5 s16s spaced by 4 bytes; total size 0x1A) */
};
_Static_assert(sizeof(struct SubItem) == 0x1A, "SubItem size");

struct TargetObj {
    u8 pad0[0x72];
    s16 currentIdx;      /* 0x72 */
    s16 nextIdx;         /* 0x74 */
    u8 pad76[6];
    s32 maxCount;        /* 0x7c */
    u8 pad80[12];
    struct SubItem *items; /* 0x8c */
};

/*
 * func_0015EDA0
 *
 * Increments an index with wrap-around. If a flag bit is set on the active item,
 * calculates the next index, resets fields on the active item, and zeroes an array
 * of 5 elements.
 */
void skidmark_begin_strip(struct TargetObj *obj)
{
    s32 next;
    s32 current = obj->currentIdx;

    if (current < obj->maxCount - 1) {
        next = current + 1;
    } else {
        next = 0;
    }
    obj->currentIdx = (s16)next;

    if (obj->items[obj->currentIdx].flags & 1) {
        s32 peek;
        s32 i;
        u8 *ptr;

        current = obj->currentIdx;
        if (current < obj->maxCount - 1) {
            peek = current + 1;
        } else {
            peek = 0;
        }
        obj->nextIdx = (s16)peek;

        obj->items[obj->currentIdx].unk2 = -1;
        obj->items[obj->currentIdx].unk0 = -1;
        obj->items[obj->currentIdx].flags = 0;

        for (i = 0; i < 5; i++) {
            ptr = (u8 *)&obj->items[obj->currentIdx];
            *(s16 *)(ptr + 8 + i * 4) = 0;
        }
    }
}
