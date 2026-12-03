/* @orig func_00186AB0 0x00186AB0 */
#include "ps2types.h"

/*
 * func_00186AB0 (0x00186AB0)
 *
 * Initializes state machine / unlock progression fields in the global game state context.
 * Evaluates requirements across several track/event/vehicle progress tables,
 * updates available entries, propagates unlocked statuses, and flags state updates.
 */

/* External globals and structures */
struct GameState {
    u8 pad0[0xaa8];
    u8 initialized;       /* 0xaa8 */
    u8 pad_aa9[3];
    s32 field_aac;        /* 0xaac */
    s32 field_ab0;        /* 0xab0 */
    s32 field_ab4;        /* 0xab4 */
    s32 field_ab8;        /* 0xab8 */
    s32 field_abc;        /* 0xabc */
    s32 count_ac0;        /* 0xac0 */
    s32 entries_ac4[14];  /* 0xac4 */
    u8 pad_afc;           /* 0xafc */
};

struct ConfigObj {
    u8 pad[0x20];
    u32 flags;            /* 0x20 */
};

struct TableEntryA {
    s32 unk0;
    s32 unk4;
    s32 unk8;
    s32 unkc;
    s32 unk10;
    s32 unk14;
    s32 unk18;
    s32 unk1c;
};

extern struct GameState *D_001F28FC;
extern struct ConfigObj *D_001F21C0;

extern u8 D_00228887;
extern u8 D_0022a4fc;
extern u8 D_0022abf0;
extern u8 D_00228640[];
extern u8 D_002287ad[];
extern u8 D_00228742[];
extern u8 D_002287be[];
extern u8 D_00228723;
extern u8 D_00228743;
extern u8 D_00228744;
extern u16 D_0022871e;

extern struct TableEntryA D_001EBA18[];
extern s16 D_001EBBE0[][3];
extern u8 D_001EBCD8[];

s32 frontend_eval_unlocks(void) {
    struct GameState *state = D_001F28FC;
    s32 changed = 0;
    s32 i;
    s32 j;
    s32 numUnlockedFlags;

    if (state->initialized != 0) {
        return 0;
    }

    state->initialized = 1;
    state->field_aac = -1;
    state->field_ab4 = -1;
    state->field_ab0 = -1;
    state->field_ab8 = -1;
    state->field_abc = -1;
    state->count_ac0 = 0;
    state->pad_afc = 0;

    if (D_00228887 != 0) {
        if (D_0022a4fc == 0 || D_0022abf0 == 0) {
            state->field_aac = 13;
        } else {
            for (i = 0; i < 12; i++) {
                if (D_00228640[i * 14 + 0x18c] == 0 &&
                    ((s8)D_00228640[i * 100 + 0x1a0c] == 0 || (s8)D_00228640[i * 140 + 0x1f20] == 0)) {
                    state->field_aac = i + 1;
                    changed = 1;
                    break;
                }
            }
        }

        if (state->field_aac >= 0 && state->field_aac < 14) {
            s32 slot = state->field_aac;
            s32 a1 = D_001EBA18[slot].unk8;
            s32 a2 = D_001EBA18[slot].unkc;

            if (D_002287ad[a1 * 2 + a2] == 0) {
                state->field_ab0 = a1;
                state->field_ab4 = a2;
                changed = 1;
            }
        }

        if (state->field_aac == 13) {
            state->field_aac = -1;
        }

        if (state->field_aac > 0 && state->field_aac < 13) {
            for (i = 0; i < 3; i++) {
                s16 val = D_001EBBE0[state->field_aac - 1][i];
                if (val != -1) {
                    if (D_00228742[val * 3] == 0) {
                        state->entries_ac4[state->count_ac0++] = val;
                        changed = 1;
                    }
                }
            }
        }

        if (state->field_aac == 12) {
            state->pad_afc = -1;
            D_00228723 = 1;
            changed = 1;
        }

        if (state->field_aac > 0 && state->field_aac < 13) {
            s32 slot = state->field_aac;
            if (D_001EBA18[slot].unk0 != 0 && D_001EBA18[slot].unk4 < 2) {
                state->field_abc = D_001EBA18[slot].unk4 + 1;
                changed = 1;
            }
        }
    }

    {
        u32 bitFlags = D_001F21C0->flags;
        for (i = 0x16; i < 0x24; i++) {
            if ((bitFlags & (1 << (i - 0x16))) != 0) {
                u8 val = D_001EBCD8[i - 0x16];
                if (D_00228742[val * 3] == 0) {
                    state->entries_ac4[state->count_ac0++] = val;
                    changed = 1;
                }
            }
        }
    }

    if (state->field_aac >= 0) {
        D_002287be[state->field_aac * 14] = 1;
    }

    if (state->field_ab0 >= 0 && state->field_ab4 > 0) {
        D_002287ad[state->field_ab0 * 2 + state->field_ab4] = 1;
    }

    if (state->field_abc > 0) {
        for (i = 0; i < 36; i++) {
            for (j = 0; j <= state->field_abc; j++) {
                if (D_00228640[i * 3 + 0x102] == 1) {
                    D_00228640[i * 3 + j + 0x102] = 1;
                }
            }
        }
    }

    numUnlockedFlags = (D_00228744 == 1) + (D_00228742[0] == 1) + (D_00228743 == 1);

    for (i = 0; i < state->count_ac0; i++) {
        if (numUnlockedFlags > 0) {
            s32 entry = state->entries_ac4[i];
            for (j = 0; j < numUnlockedFlags; j++) {
                D_00228742[entry * 3 + j] = 1;
            }
        }
    }

    if (changed != 0) {
        D_0022871e = 1;
    }
    return changed;
}
