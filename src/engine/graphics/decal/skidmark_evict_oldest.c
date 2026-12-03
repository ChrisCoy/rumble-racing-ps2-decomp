/* @orig func_0015EAF0 0x0015EAF0 */
#include "ps2types.h"

/*
 * func_0015EAF0
 * Advances an index / sequence state, matches an ID in an array of entries,
 * decrements a counter if matched, and resets/clears slot data when reaching
 * the end of a sequence.
 */
void skidmark_evict_oldest(u8 *obj)
{
    s16 currentIdx;
    u8 *slot;
    s32 maxCount;
    s16 nextVal;
    s16 targetVal;
    s16 nextTarget;
    s32 i;
    u8 *entryPtr;
    u8 *subArray;

    currentIdx = *(s16 *)(obj + 0x74);
    /* slot = obj->0x8c + currentIdx * 26 */
    slot = *(u8 **)(obj + 0x8c) + currentIdx * 26;

    if ((slot[4] & 1) == 0) {
        return;
    }

    maxCount = *(s32 *)(obj + 0x78);
    nextVal = *(s16 *)(obj + 0x70) + 1;
    if (nextVal >= maxCount) {
        nextVal = 0;
    }

    targetVal = *(s16 *)slot;
    if (nextVal != targetVal) {
        return;
    }

    nextTarget = targetVal + 1;
    if (nextTarget >= maxCount) {
        nextTarget = 0;
    }
    *(s16 *)slot = nextTarget;

    subArray = *(u8 **)(obj + 0x88);
    entryPtr = slot;
    for (i = 0; i < 5; i++, entryPtr += 4) {
        u16 val = *(u16 *)(entryPtr + 8);
        if (val > 0) {
            u16 expected = *(u16 *)(subArray + (s32)nextVal * 0x30 + 0x28);
            if (*(u16 *)(slot + i * 4 + 6) == expected) {
                *(u16 *)(slot + i * 4 + 8) = val - 1;
            }
            break;
        }
    }

    if ((slot[4] & 2) != 0) {
        if (*(s16 *)slot == *(s16 *)(slot + 2)) {
            *(s16 *)(slot + 2) = -1;
            *(s16 *)slot = -1;
            slot[4] = 0;

            entryPtr = slot;
            for (i = 0; i < 4; i += 2, entryPtr += 8) {
                *(s16 *)(entryPtr + 8) = 0;
                *(s16 *)(entryPtr + 12) = 0;
            }

            for (; i < 5; i++, entryPtr += 4) {
                *(s16 *)(slot + i * 4 + 8) = 0;
            }

            nextVal = *(s16 *)(obj + 0x74) + 1;
            if (nextVal >= *(s32 *)(obj + 0x7c)) {
                nextVal = 0;
            }
            *(s16 *)(obj + 0x74) = nextVal;
        }
    }
}
