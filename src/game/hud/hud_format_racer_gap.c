/* @orig func_001B0ED0 0x001B0ED0 */
#include "ps2types.h"

/* Callee declarations */
extern s32 race_calc_gap_dist_time(void *a0, void *a1, void *a2, f32 *a3); /* func_0017B350 */
extern void sprintf(char *dst, const char *fmt, ...); /* func_0011AA40 */
extern void strcpy(char *dst, const char *src); /* func_0011AF44 */

/* External data references */
extern s32 D_00000B80;
extern void *D_00000B8C[];
extern void *D_00000B94[];
extern s8 D_00000A55;
extern u32 D_00001134[];
extern s8 D_00000A81[];
extern u8 D_00000A82[];
extern void *D_FFFF9590[];
extern u32 D_FFFFB77C;

/**
 * func_001B0ED0
 *
 * Formats time / position info comparison between two objects/racers.
 */
u32 hud_format_racer_gap(u8 *param_1, char *param_2)
{
    s8 idx;
    void *obj_s0;
    void *obj_s1;
    char buffer[72];
    u32 temp_out;
    f32 diff_time;

    *param_2 = 0;
    idx = *(s8 *)(param_1 + 0xF0);

    obj_s0 = NULL;
    if (idx > 0) {
        obj_s0 = D_00000B8C[idx];
    }

    obj_s1 = NULL;
    if (idx < (s32)(D_00000B80 - 1)) {
        obj_s1 = D_00000B94[idx];
    }

    if (obj_s0 == NULL && obj_s1 == NULL) {
        return 0;
    }

    if (obj_s0 != NULL && *(s32 *)((u8 *)obj_s0 + 0x10C) != 0) {
        obj_s0 = NULL;                 /* (delay slot clears s0 on both paths) */
        if (obj_s1 == NULL) {
            return 0;
        }
    }

    if (D_00000A55 < 0 && *(u8 *)(param_1 + 0xC6) == 1 && obj_s1 != NULL) {
        u8 *p158 = *(u8 **)(param_1 + 0x158);
        u32 bVal = *p158;
        u32 mask = *(u32 *)(p158 + 0xC);
        if ((mask & D_00001134[bVal * 13]) != 0) {
            obj_s0 = NULL;
        }
    }

    if (obj_s0 != NULL) {
        obj_s1 = obj_s0;
    }

    race_calc_gap_dist_time(param_1, obj_s1, &temp_out, &diff_time);

    {
        void *target = obj_s1;
        void *data_ptr;
        u8 val_137 = *(u8 *)((u8 *)target + 0x137);

        if (*(u8 *)((u8 *)target + 0xC6) == 1) {
            s32 a0_val = (s32)D_00000A81[val_137 * 8];
            data_ptr = (void *)((u8 *)0x228640 + a0_val * 11 + 0xC4);
        } else {
            u32 a0_uval = D_00000A82[val_137 * 8];
            data_ptr = D_FFFF9590[a0_uval * 7];
        }

        if (diff_time <= 99.0f) {
            buffer[0] = (obj_s0 != NULL) ? '-' : '+';
            {
                s32 total_tenths = (s32)(diff_time * 10.0f);
                s32 sec = total_tenths / 10;
                s32 tenths = total_tenths % 10;
                sprintf(&buffer[1], (const char *)0x001E9398, sec, tenths, data_ptr);   /* %s = name in $t0 (0x1B1030/0x1B105C) */
            }
        } else {
            sprintf(&buffer[0], (const char *)0x001E93A8, D_FFFFB77C, data_ptr);
        }
    }

    strcpy(param_2, buffer);

    return (obj_s0 != NULL) ? 2 : 1;
}
