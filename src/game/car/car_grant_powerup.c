/* @orig func_00180A60 0x00180A60 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern u32 math_rand_next_b(void); /* func_00127E70 */
extern void hud_show_banner(u8 arg1, u32 arg2, f32 arg0); /* func_001D42A0 */

/*
 * Global variables referenced via $gp offsets
 */
extern u32 D_001EB7E4[]; /* gp - 0x5f0c (struct/array of size 12 per element) */
extern struct {
    u8 pad[0x2c];
    s32 field_2c;
} *D_00000AD0;           /* gp + 0x0ad0 */
extern s32 D_00000C30[]; /* gp + 0x0c30: array of counters, element stride = (x * 23) * 4 = 92 bytes */

/*
 * func_00180A60
 *
 * Scans an array of 2 slots starting at offset 0x134. If an empty/negative slot
 * is found, registers the parameter id, initializes associated data, and updates
 * state timers or triggers external updates based on mode (offset 0xc6).
 */
s32 car_grant_powerup(u8 *obj, s32 id) {
    s32 i;
    u8 mode;

    for (i = 0; i < 2; i++) {
        if ((s8)obj[0x134 + i] < 0) {
            obj[0x134 + i] = (u8)id;
            *(u32 *)&obj[0x124 + i * 4] = *(u32 *)((u8 *)D_001EB7E4 + id * 12);
            break;
        }
    }

    if (i >= 2) {
        return 0;
    }

    mode = obj[0xc6];
    if (mode == 1) {
        u8 *sub = *(u8 **)&obj[0x158];
        u32 index = (u32)*sub;

        if (D_00000AD0->field_2c == 0) {
            /* index * 23 * sizeof(s32) */
            s32 *counter = (s32 *)((u8 *)D_00000C30 + (index * 23) * 4);
            (*counter)++;
        }

        hud_show_banner( *sub, (u8)id, 1.0f);
        return 1;
    }

    if (mode == 7 && (s8)obj[0x135] < 0) {
        u32 randVal = math_rand_next_b();
        u8 *sub = *(u8 **)&obj[0x158];

        if (id == 4) {
            if ((randVal & 0x10) != 0 || (s8)obj[0xf0] == 0) {
                *(u32 *)&sub[0x74] = 0x8ca0;
            } else {
                *(u32 *)&sub[0x74] = 0x0e10;
            }
        } else if (id == 9) {
            *(u32 *)&sub[0x74] = (randVal & 0x3ff) + 0x41a0;
        } else {
            *(u32 *)&sub[0x74] = (randVal & 0x3fff) + 0x0960;
        }
    }

    return 1;
}
