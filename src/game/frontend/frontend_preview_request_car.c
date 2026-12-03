/* @orig func_001A6960 0x001A6960 */
#include "ps2types.h"

/* Extern declarations */
extern u8 frontend_get_car_unlock(s32 row, s32 col);
extern void frontend_showroom_reset_car(s32 arg0);

#define D_00120C    ((u8 *)GP32(0x120C))
#define D_001210    (GP32(0x1210))
#define D_00143E    (GP8(0x143E))
#define D_FFFF9590  ((u8 *)(ps2_gp - 0x6A70))

/*
 * func_001A6960:
 * Manages allocation/state of entries (likely audio or texture channels / slots)
 * based on channel index, row, and column IDs.
 */
void frontend_preview_request_car(s32 channel, s32 id1, s32 id2) {
    s32 i;
    u8 *base = D_00120C;

    if (frontend_get_car_unlock(*(u8 *)(base + channel + 0x78c), *(u8 *)(base + channel + 0x78e)) == 0) {
        *(s8 *)(base + channel + 0x790) = -1;
    }

    if (D_00143E == 0) {
        for (i = 0; i < 3; i++) {
            u8 *entry = base + i * 0x14;
            if (entry[0x730] == 0) {
                u32 *ptr = *(u32 **)(entry + 0x738);
                if (ptr != NULL) {
                    u32 val = ptr[8] - 10000; /* offset 0x20 */
                    u32 target = (u32)(id2 + D_FFFF9590[id1 * 7 * 4 + 6] * 3);
                    if (val == target) {
                        s32 j;
                        for (j = 0; j < 3; j++) {
                            u8 *e2 = base + j * 0x14;
                            if (j != i && *(u8 *)(e2 + channel + 0x72c) != 0) {
                                if (e2[0x72e] != 0 || e2[0x730] != 0) {
                                    *(u8 *)(e2 + channel + 0x72c) = 0;
                                    if (e2[0x72c] == 0 && e2[0x72d] == 0) {
                                        e2[0x72e] = 0;
                                        e2[0x730] = 0;
                                    }
                                }
                            }
                        }

                        *(u8 *)(entry + channel + 0x72c) = 1;
                        entry[0x72e] = 1;
                        entry[0x730] = 0;
                        *(u32 *)(entry + 0x734) = D_001210;
                        *(u32 *)(base + channel * 4 + 0x780) = *(u32 *)(entry + 0x73c);

                        frontend_showroom_reset_car(channel);

                        if (frontend_get_car_unlock(*(u8 *)(base + channel + 0x78c), *(u8 *)(base + channel + 0x78e)) != 1) {
                            return;
                        }

                        if (*(s8 *)(base + channel + 0x790) == -1) {
                            *(s8 *)(base + channel + 0x790) = -2;
                        } else {
                            *(s8 *)(base + channel + 0x790) = 1;
                        }
                        return;
                    }
                }
            }
        }
    }

    for (i = 0; i < 3; i++) {
        u8 *entry = base + i * 0x14;
        if (entry[0x730] != 0 && entry[0x72e] == 0 && *(u8 *)(entry + channel + 0x72c) != 0) {
            if (entry[0x731] != (u8)id1 || entry[0x732] != (u8)id2) {
                entry[0x731] = (u8)id1;
                entry[0x732] = (u8)id2;
            }
            entry[0x730] = 1;
            return;
        }
    }

    {
        s32 free_slots[3];
        s32 free_count = 0;

        for (i = 0; i < 3; i++) {
            u8 *entry = base + i * 0x14;
            if (entry[0x730] == 0 && entry[0x72e] == 0) {
                free_slots[free_count] = i;
                free_count++;
            }
        }

        if (free_count == 0) {
            base[0x76d] = (u8)id1;
            base[0x76e] = (u8)id2;
            base[0x76c] = (s8)channel;
            base[0x76a] = 1;
            *(s8 *)(base + channel + 0x790) = -1;
        } else {
            s32 best_idx = 0;
            if (free_count > 1) {
                for (i = 1; i < free_count; i++) {
                    u32 t_cur = *(u32 *)(base + free_slots[i] * 0x14 + 0x734);
                    u32 t_best = *(u32 *)(base + free_slots[best_idx] * 0x14 + 0x734);
                    if (t_cur < t_best) {
                        best_idx = i;
                    }
                }
            }

            {
                s32 chosen = free_slots[best_idx];
                u8 *chosen_entry = base + chosen * 0x14;
                chosen_entry[0x72d] = 0;
                chosen_entry[0x72c] = 0;
                *(u8 *)(chosen_entry + channel + 0x72c) = 1;
                chosen_entry[0x731] = (u8)id1;
                chosen_entry[0x732] = (u8)id2;
                chosen_entry[0x730] = 1;
                *(s8 *)(base + channel + 0x790) = -1;
            }
        }
    }
}
