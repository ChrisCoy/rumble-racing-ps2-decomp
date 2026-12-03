/* @orig func_0017BB00 0x0017BB00 */
#include "ps2types.h"

struct Item {
    u8 pad0[0xc6];
    u8 unk_c6;
    u8 padC7[0x45];
    s32 unk_10c;
    u8 pad110[0x27];
    u8 unk_137;
};

struct Entry {
    u8 pad0[4];
    u8 unk_4;
    u8 pad5[3];
    s32 unk_8;
    s32 unk_c;
    u8 pad10[8];
};

extern struct Item *D_001F2280[];
extern s32 D_001F2270;
extern s32 D_001F22B8;
extern u8 *D_001F21C0;
extern u8 D_001F21E4;
extern struct Entry D_00228640[];

extern void race_update_standings(s32 deltaTime); /* func_00175210 */
extern void race_calc_gap_dist_time(struct Item *a0, struct Item *a1, void *a2, f32 *a3); /* func_0017B350 */

/*
 * func_0017BB00
 *
 * Checks game/race status flag; if zero, updates entry times and rankings
 * for active items, calls func_00175210, and finalizes slot order.
 */
void race_finalize_standings(void) {
    s32 i;
    u8 stack_pad[4];
    f32 time;

    if (*(s32 *)(D_001F21C0 + 0x2c) != 0) {
        return;
    }

    D_001F21E4 = 0xb;

    for (i = 0; i < D_001F2270; i++) {
        struct Item *item = D_001F2280[i];

        if (item->unk_10c == 0 && item->unk_c6 != 1) {
            if (i <= 0) {
                time = 0.0f;
            } else {
                race_calc_gap_dist_time(item, D_001F2280[0], stack_pad, &time);
            }
            D_001F2280[i]->unk_10c = (D_001F22B8 - 0xe10) + (s32)(time * 1200.0f);
        }

        {
            struct Entry *entry = &D_00228640[D_001F2280[i]->unk_137];

            if (entry->unk_4 == 0) {
                entry->unk_8 = (item->unk_10c + 1) / 12;
                if (entry->unk_c == 0) {
                    entry->unk_c = entry->unk_8;
                }
                entry->unk_4 = (u8)(i + 1);
            }
        }
    }

    race_update_standings(0);

    for (i = 0; i < D_001F2270; i++) {
        struct Item *item = D_001F2280[i];
        D_00228640[item->unk_137].unk_4 = (u8)(i + 1);
    }
}
