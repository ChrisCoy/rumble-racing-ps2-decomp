/* @orig func_001A6F90 0x001A6F90 */
#include "ps2types.h"

/* Forward declaration / target prototype */
void frontend_preview_on_o3d_loaded(void *param_1, u32 param_2);

/* Known callees */
extern u8 frontend_get_car_unlock(s32 row, s32 col);

/* Unknown callees */
extern void heap_free(void *param_1);
extern void frontend_preview_request_car(s32 a0, s32 a1, s32 a2);
extern void frontend_showroom_set_slot(s32 index, s32 mode);
extern void frontend_showroom_reset_car(s32 idx);

/* Global variables referenced */
extern volatile u8 D_001F2B2C; /* 0x143c($gp) */
extern u8 D_001F2B2D;          /* 0x143d($gp) */
extern u8 D_001F2B2E;          /* 0x143e($gp) */
extern u8 *D_001F28FC;         /* 0x120c($gp) */
extern u32 D_001F2900;         /* 0x1210($gp) */
extern u8 D_001F30D0;          /* 0x19e0($gp) */
extern u8 D_0022871A;          /* 0x0022871a (lui 0x23, -0x78e6) */

/*
 * func_001A6F90:
 * Processes game action / object event updates conditionally based on
 * timer / param bounds and internal state flags.
 */
void frontend_preview_on_o3d_loaded(void *param_1, u32 param_2)
{
    u8 *base;
    u32 s0;
    u32 s3;
    u8 *a0_ptr;
    s32 s1;
    s32 s2;
    u32 v1_loop;
    u8 *inner_ptr;
    s32 handled;

    if (param_1 == NULL || param_2 < 10000) {
        return;
    }

    while (D_001F2B2C != 0) {
        /* spin */
    }

    base = D_001F28FC;
    D_001F2B2D = 1;

    handled = 0;
    if (*(s16 *)base == 0x4b0 || *(s16 *)base == 0x6a4 || *(s16 *)base == 0x708) {
        s0 = D_001F30D0;
        s3 = (s0 * 5) << 2; /* s0 * 20 */
        a0_ptr = base + s3;

        if (a0_ptr[0x730] == 2) {
            if (a0_ptr[0x72f] == 0) {
                a0_ptr[0x730] = 0;
            } else {
                frontend_showroom_set_slot(s0, 2);
                *(void **)(D_001F28FC + s3 + 0x738) = param_1;
                frontend_showroom_set_slot(s0, 0);

                s2 = 0;
                for (s1 = 0; s1 < (s32)D_0022871A; s1++) {
                    u8 *cur_base = D_001F28FC;
                    if (*(cur_base + s3 + s1 + 0x72c) != 0) {
                        *(u32 *)(cur_base + s2 + 0x780) = *(u32 *)(cur_base + s3 + 0x73c);
                        frontend_showroom_reset_car(s1);

                        inner_ptr = cur_base;
                        for (v1_loop = 0; v1_loop < 3; v1_loop++) {
                            if (v1_loop != s0) {
                                u8 *p = inner_ptr + s1 + 0x72c;
                                if (*p != 0) {
                                    if (inner_ptr[0x72e] != 0 || inner_ptr[0x730] != 0) {
                                        *p = 0;
                                        if (inner_ptr[0x72c] == 0 && inner_ptr[0x72d] == 0) {
                                            inner_ptr[0x72e] = 0;
                                            inner_ptr[0x730] = 0;
                                        }
                                    }
                                }
                            }
                            inner_ptr += 0x14;
                        }

                        if (frontend_get_car_unlock(cur_base[s1 + 0x78c], cur_base[s1 + 0x78e]) == 1) {
                            s8 *dst = (s8 *)(cur_base + s1 + 0x790);
                            if (*dst == -1) {
                                *dst = (s8)0xfe;
                            } else {
                                *dst = 1;
                            }
                        }
                    }
                    s2 += 4;
                }

                handled = 1;
                D_001F28FC[s3 + 0x72e] = 1;
                D_001F28FC[s3 + 0x730] = 0;
                *(u32 *)(D_001F28FC + s3 + 0x734) = D_001F2900;
            }
        }
    }

    if (!handled) {
        typedef void (*Callback)(void *);
        Callback cb = *(Callback *)((u8 *)param_1 + 8);
        cb(param_1);
        heap_free(param_1);
    }

    base = D_001F28FC;
    D_001F2B2D = 0;

    if (base[0x76a] != 0) {
        base[0x76a] = 0;
        base = D_001F28FC;
        frontend_preview_request_car(base[0x76c], base[0x76d], base[0x76e]);
    }

    D_001F2B2E = 0;
}
