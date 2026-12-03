/* @orig func_001A75A0 0x001A75A0 */
#include "ps2types.h"

/*
 * Binary search lookup in an array of key-value pairs (8 bytes each: s32 key, s32 value).
 * Looks up target key 'target' in a sorted table accessed via global pointer D_001F28FC.
 */

struct KeyValEntry {
    s32 key;
    s32 value;
};

struct TableHeader {
    u8 pad[0x44c];
    s32 count;
    struct KeyValEntry *entries;
};

extern struct TableHeader *D_001F28FC;

/**
 * ui_string_get - look up text id `target` (negative ids count as 0) in the sorted (id -> value) table of the state
 * at D_001F28FC (entry count at +0x44C, entries pointer at +0x450) with a halving binary search and return the value
 * (the string pointer); 0 when the id is absent. 28 callers draw, copy or compare the result.
 * @orig func_001A75A0
 */
s32 ui_string_get(s32 target) {
    struct TableHeader *header = D_001F28FC;
    s32 count = header->count;
    s32 index;
    s32 step;

    if (target < 0) {
        target = 0;
    }

    step = count / 2;
    index = step;

    while (index < count) {
        struct KeyValEntry *entry = &header->entries[index];

        if (target == entry->key) {
            return entry->value;
        }

        step = step / 2;
        if (step <= 0) {
            step = 1;
        }

        if (target < entry->key) {
            index -= step;
        } else {
            index += step;
        }
    }

    return 0;
}
