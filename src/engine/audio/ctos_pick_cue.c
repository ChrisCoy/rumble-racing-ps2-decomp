/* @orig func_00125B50 0x00125B50 */
#include "ps2types.h"

/*
 * Struct representing an entry in the table at D_001E8... / gp relative offset -0x1930.
 * Size: 0xC (12 bytes)
 */
struct SoundSlot {
    s16 base_id;   /* 0x00: base sound ID */
    s16 count;     /* 0x02: number of sound variations */
    s16 last_var;  /* 0x04: last played variation index */
    s16 pad_6;     /* 0x06 */
    s32 last_time; /* 0x08: timestamp when sound was last played */
};

extern struct SoundSlot D_001DE6D0[];
extern s32* D_001F21C0;
extern s32 D_001F2270;
extern s32 D_001F22B8;
extern u8 D_001E7990[];
extern f32 D_001E7AD0[];

extern s32 math_rand_next_a(void); /* func_00127ED0 */

/**
 * ctos_pick_cue - select a voice/audio cue variation from the 77-bucket CtosBucket table (gp-0x1930).
 *
 * Applies probability and cooldown checks against D_001F22B8; returns the chosen cue ID or -1.
 * 12 callers.
 * @orig func_00125B50
 */
s32 ctos_pick_cue(u32 eventIndex, s32 param_2) {
    u32 idx = eventIndex & 0xff;
    s32 state = D_001F21C0[13]; // 0x34 / 4 = 13 (offset 0x34)
    struct SoundSlot *slot;
    s32 count;
    s32 rnd;
    s32 var;
    s32 minInterval;

    if (state < 0) {
        return -1;
    }

    if (D_001F2270 == 1) {
        return -1;
    }

    slot = &((struct SoundSlot *)(ps2_gp - 0x1930))[idx];
    count = slot->count;
    if (count <= 0) {
        return -1;
    }

    rnd = math_rand_next_a();
    if (D_001E7990[state + idx * 4] < ((u32)rnd % 100)) {
        return -1;
    }

    /*
     * Cooldown calculation:
     * param_2 * 0x4b0 (1200) + (s32)(D_001E7AD0[state] * 1200.0f)
     * (0x44960000 = 1200.0f)
     */
    minInterval = param_2 * 1200 + (s32)(D_001E7AD0[state] * 1200.0f);
    if ((D_001F22B8 - slot->last_time) < minInterval) {
        return -1;
    }

    slot->last_time = D_001F22B8;

    if (count == 1) {
        var = 0;
    } else {
        u32 r = (u32)math_rand_next_a();
        var = (s32)(r >> 1) % count;
        if (var == slot->last_var) {
            var++;
            if (var == count) {
                var = 0;
            }
        }
    }

    slot->last_var = (s16)var;
    return slot->base_id + var;
}
