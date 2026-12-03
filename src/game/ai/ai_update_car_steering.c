/* @orig func_00178C90 0x00178C90 */
#include "ps2types.h"

extern u8 *ai_find_nearest_cars(void *, u8 **, u8 **, f32 *, f32 *);
extern void car_update_draft_meter(f32, void *, u8 *, u32);
extern void ai_scan_nearby_hazards(void *, u8 **, f32 *, u8 **, f32 *, u32);
extern f32 math_calc_heading_diff(f32 param_1, f32 *param_2, f32 *param_3, f32 *param_4);
extern void *track_raycast_walls(f32 *p0, f32 *p1, f32 *out_normal);
extern s32 math_rand_next_b(void);
extern u32 math_rand_next_a(void);
extern void ai_interp_lookahead_pos(void *);
extern void race_check_car_respawn(void *);

void ai_update_car_steering(u8 *arg0, u32 arg1) {
    f32 *ai;
    f32 *ai2;
    u8 *near_car, *obj_c, *obj_20, *obj_18, *obj_14, *node;
    f32 dist_c, dist_10, dist_8, dist_4;
    u32 excl_id;
    f32 half_w, ang, ang_lim, off_x, off_z, scale;
    f32 tmp_pt[4];
    s32 i, lim;
    s8 w_type;

    ai = *(f32 **)(arg0 + 0x158);
    ai[0x11] = (ai[0x12] + 8.0f) * 93.8666f * 0.0008f;
    ((u32 *)ai)[5] &= 0xFFFF0BFF;

    near_car = ai_find_nearest_cars(arg0, &obj_c, &obj_20, &dist_c, &dist_10);
    car_update_draft_meter(dist_c, arg0, obj_c, arg1);

    excl_id = 0xFFFFFFFF;
    if (obj_c != (u8 *)0 && obj_c[0xC6] == 7) {
        excl_id = *(u32 *)(*(u8 **)(obj_c + 0x158) + 0x7C);
    }
    ai_scan_nearby_hazards(arg0, &obj_18, &dist_8, &obj_14, &dist_4, excl_id);

    node = *(u8 **)(ai + 4) + *(s16 *)(ai + 0x14) * 0x20;
    half_w = *(f32 *)(node + 0x10) * 0.5f;

    if ((*(u16 *)(node + 0x18) & 2) == 0 && obj_18 != (u8 *)0 &&
        (*(f32 *)(arg0 + 0xD8) * 2.5f) / (*(f32 *)(arg0 + 0x114) * 93.8666f * 0.0008f) < dist_8 &&
        dist_8 < (f32)*((u8 *)ai + 0x3B) * 0.025f + 5.3125f) {
        ang = math_calc_heading_diff(*(f32 *)(arg0 + 0x11C), (f32 *)(obj_18 + 0x40), (f32 *)(arg0 + 0x40), NULL);
        ang_lim = (*(s32 *)GP32(0xAD0) == 1) ? 0.43633232f : 0.34906587f;
        if (arg0[0xF0] == 0) {
            ang_lim *= 0.75f;
        }
        if ((ang < 0.0f ? -ang : ang) < ang_lim &&
            (*(s32 *)(*(u8 **)(arg0 + 0x158) + 0x60) > 0 || track_raycast_walls((f32 *)(arg0 + 0x40), (f32 *)(obj_18 + 0x40), NULL) == 0)) {
            *(s32 *)(*(u8 **)(arg0 + 0x158) + 0x60) = 0x78;
            if ((s8)arg0[0x134] >= 0 && (s8)arg0[0x135] >= 0 && ((s32 *)ai)[0x1D] > 0xF0) {
                ((s32 *)ai)[0x1D] = (s32)((u32)math_rand_next_b() % 0xF0);
            }
            ai[0] = *(f32 *)(obj_18 + 0x40);
            ai[1] = *(f32 *)(obj_18 + 0x44);
            ai[2] = *(f32 *)(obj_18 + 0x48);
            ((u32 *)ai)[5] |= 0x8000;
            ((u32 *)ai)[0x1F] = *(u16 *)(obj_18 + 0xC0);
            return;
        }
    }

    ((u32 *)ai)[0x1F] = 0xFFFFFFFF;
    if (obj_c != (u8 *)0 && (*(u32 *)(arg0 + 0x120) & 2) == 0 &&
        *(f32 *)(arg0 + 0xD8) - *(f32 *)(obj_c + 0xD8) > 1.877332f &&
        (obj_14 == (u8 *)0 || dist_c < dist_4)) {
        obj_14 = obj_c;
        dist_4 = dist_c;
        if (obj_c[0xC6] == 1 && ((s32 *)ai)[0x1B] < 0 && *(s32 *)(arg0 + 0x10C) == 0) {
            ((u32 *)ai)[0x1C] = (math_rand_next_a() & 0x3FF) + 600;
            ((s32 *)ai)[0x1B] = (s32)(math_rand_next_a() % 72000 + 18000);
        }
    }

    if (obj_14 != (u8 *)0 && dist_4 > 0.3125f && *((s8 *)ai + 0x39) < 1 &&
        dist_4 < (f32)*((u8 *)ai + 0x3B) * 0.0125f + 4.6875f &&
        ((*(u16 *)(node + 0x18) & 2) == 0 || (*((u8 *)ai + 0x40) == 0 && *((u8 *)ai + 0x41) == 0)) &&
        (*(s32 *)(*(u8 **)(arg0 + 0x158) + 0x60) > 0 || track_raycast_walls((f32 *)(arg0 + 0x40), (f32 *)(obj_14 + 0x40), NULL) == 0)) {
        *(s32 *)(*(u8 **)(arg0 + 0x158) + 0x60) = 0x78;
        ang = math_calc_heading_diff(*(f32 *)(arg0 + 0x11C), (f32 *)(obj_14 + 0x40), (f32 *)(arg0 + 0x40), NULL);
        if ((ang < 0.0f ? -ang : ang) < 0.3926991f) {
            if (obj_14[0xC6] == 0x65) {
                half_w *= 0.75f;
            } else {
                u8 *b_box = *(u8 **)(obj_14 + 0x80);
                if (b_box == (u8 *)0) {
                    half_w = *(f32 *)(obj_14 + 0x74);
                } else {
                    half_w = *(f32 *)(b_box + 0x48);
                    if (half_w < *(f32 *)(b_box + 0x40)) {
                        half_w = *(f32 *)(b_box + 0x40);
                    }
                }
                half_w += 0.4375f;
            }
            {
                f32 dx = *(f32 *)(obj_14 + 0x40) - *(f32 *)(arg0 + 0x40);
                f32 dy = *(f32 *)(obj_14 + 0x44) - *(f32 *)(arg0 + 0x44);
                f32 dz = *(f32 *)(obj_14 + 0x48) - *(f32 *)(arg0 + 0x48);
                f32 inv = 1.0f / __builtin_sqrtf((dx * dx + dy * dy) + dz * dz);
                f32 nx = dx * inv;
                f32 ny = dy * inv;
                f32 nz = dz * inv;
                if (ang < 0.0f) {
                    tmp_pt[0] = *(f32 *)(obj_14 + 0x40) + nz * half_w;
                    tmp_pt[2] = *(f32 *)(obj_14 + 0x48) - nx * half_w;
                } else {
                    tmp_pt[0] = *(f32 *)(obj_14 + 0x40) - nz * half_w;
                    tmp_pt[2] = *(f32 *)(obj_14 + 0x48) + nx * half_w;
                }
                tmp_pt[1] = *(f32 *)(obj_14 + 0x44) + ny * half_w;
                tmp_pt[3] = 1.0f;
            }
            ang_lim = math_calc_heading_diff(math_calc_heading_diff(0.0f, (f32 *)tmp_pt, (f32 *)(arg0 + 0x40), NULL), (f32 *)(obj_14 + 0x40), (f32 *)(arg0 + 0x40), NULL);
            if ((ang < 0.0f ? -ang : ang) < (ang_lim < 0.0f ? -ang_lim : ang_lim)) {
                ai[0] = tmp_pt[0];
                ai[1] = *(f32 *)(node + 8);
                ai[2] = tmp_pt[1];
            }
            ((u32 *)ai)[5] |= 0x4000;
            return;
        }
    }

    if (near_car != (u8 *)0) {
        for (i = 0; i < 2; i++) {
            w_type = (s8)arg0[i + 0x134];
            if (w_type == 1 || w_type == 9) {
                if (near_car[0xC8] == arg0[0xC8]) {
                    if (((s32 *)ai)[i + 0x1D] < 0x4B0) {
                        ((s32 *)ai)[i + 0x1D] += 6000;
                    }
                    lim = *(s32 *)(arg0 + i * 4 + 0x124);
                    if (lim < ((s32 *)ai)[i + 0x1D]) {
                        ((s32 *)ai)[i + 0x1D] = lim - 0x78;
                    }
                } else {
                    ang = (near_car == obj_c) ? dist_c : dist_10;
                    if ((ang < 0.0f ? -ang : ang) < 0.9375f) {
                        goto short_timer;
                    }
                }
            } else if (w_type == 5 || w_type == 3 || w_type == 7 || w_type == 0) {
                if (obj_20 == (u8 *)0 || obj_20[0xC8] == arg0[0xC8]) {
                    if (((s32 *)ai)[i + 0x1D] < 0x4B0) {
                        ((s32 *)ai)[i + 0x1D] += 6000;
                    }
                    lim = *(s32 *)(arg0 + i * 4 + 0x124);
                    if (lim < ((s32 *)ai)[i + 0x1D]) {
                        ((s32 *)ai)[i + 0x1D] = lim - 0x78;
                    }
                } else {
short_timer:
                    if (((s32 *)ai)[i + 0x1D] > 600) {
                        ((s32 *)ai)[i + 0x1D] = (s32)((u32)math_rand_next_b() % 600);
                    }
                    lim = *(s32 *)(arg0 + i * 4 + 0x124);
                    if (lim < ((s32 *)ai)[i + 0x1D]) {
                        ((s32 *)ai)[i + 0x1D] = lim - 0x78;
                    }
                }
            } else if (w_type == 0x0B) {
                goto short_timer;
            }
        }

        if (obj_c != (u8 *)0) {
            if ((*(u32 *)(arg0 + 0x120) & 2) != 0) {
                goto fallback_path;
            }
            ang = ai[0x0C] - *(f32 *)(arg0 + 0x11C);
            if ((ang < 0.0f ? -ang : ang) > 0.5235988f) {
                goto fallback_path;
            }
            if (dist_c <= 1.25f &&
                *(f32 *)(arg0 + 0xD8) - *(f32 *)(obj_c + 0xD8) >= 0.03754664f) {
                if (*(f32 *)(arg0 + 0xD8) < ((ai[0x12] * 93.8666f) * 0.0008f) * 0.25f) {
                    goto fallback_path;
                }
                ang = math_calc_heading_diff(*(f32 *)(arg0 + 0x11C), (f32 *)(obj_c + 0x40), (f32 *)(arg0 + 0x40), NULL);
                if ((ang < 0.0f ? -ang : ang) > 0.3926991f) {
                    goto fallback_path;
                }
                if ((*(u32 *)(obj_c + 0x120) & 2) != 0) {
                    ai[0x11] = *(f32 *)(obj_c + 0xD8) - 0.15018655f;
                    goto fallback_path;
                }
                if (obj_c[0xC6] == 7 && *((u8 *)ai + 0x40) == 0 &&
                    *(u8 *)(*(u8 **)(obj_c + 0x158) + 0x3D) < *((u8 *)ai + 0x3D) &&
                    *(f32 *)(arg0 + 0xD8) - *(f32 *)(obj_c + 0xD8) < 0.7509328f) {
                    ai[0x11] *= 0.9f;
                }
                if ((*(u16 *)(node + 0x18) & 2) == 0 && ((s32)GP32(0xAE0) < 1 || half_w >= 0.375f)) {
                    off_z = 0.75f;
                    off_x = 0.75f;
                    if (obj_c[0xC6] == 1) {
                        if (((s32 *)ai)[0x1B] < 0 && *(s32 *)(arg0 + 0x10C) == 0) {
                            ((u32 *)ai)[0x1C] = (math_rand_next_a() & 0x3FF) + 600;
                            ((s32 *)ai)[0x1B] = (s32)(math_rand_next_a() % 72000 + 18000);
                        }
                        if (*(f32 *)(obj_c + 0x30) > 0.0f) off_z = -0.75f;
                        if (*(f32 *)(obj_c + 0x38) > 0.0f) off_x = -0.75f;
                    } else {
                        if (**(f32 **)(obj_c + 0x158) - *(f32 *)(obj_c + 0x40) > 0.0f) off_z = -0.75f;
                        if (*(f32 *)(*(u8 **)(obj_c + 0x158) + 8) - *(f32 *)(obj_c + 0x48) < 0.0f) off_x = -0.75f;
                    }
                    ((u32 *)ai)[5] |= 0x2000;
                    scale = -(dist_c - 3.125f);
                    if (scale < -3.125f) scale = -3.125f;
                    if (scale > 3.125f) scale = 3.125f;
                    if (obj_c[0xC6] == 7) scale += scale * 0.5f;
                    ai[0] = off_x + (*(f32 *)(obj_c + 0x40) + *(f32 *)(obj_c + 0x30) * scale);
                    ai[1] = *(f32 *)(node + 8);
                    ai[2] = off_z + (*(f32 *)(obj_c + 0x48) + *(f32 *)(obj_c + 0x38) * scale);
                    return;
                }
                if (*((u8 *)ai + 0x40) == 0 && *((u8 *)ai + 0x41) == 0) {
                    ai[0x11] = *(f32 *)(obj_c + 0xD8);
                }
            }
        }

        if (obj_20 != (u8 *)0 && obj_20[0xC6] != 7 &&
            *(f32 *)(arg0 + 0xD8) <= *(f32 *)(obj_20 + 0xD8) &&
            obj_20[0xC8] != arg0[0xC8] &&
            dist_10 >= -((f32)*((u8 *)ai + 0x3C) * 0.00625f + 3.125f) &&
            half_w <= 0.4375f) {
            off_x = 0.4375f;
            off_z = 0.4375f;
            if (obj_20[0xC6] == 1) {
                if (*(f32 *)(obj_20 + 0x30) > 0.0f) off_z = -0.4375f;
                if (*(f32 *)(obj_20 + 0x38) > 0.0f) off_x = -0.4375f;
            } else {
                if (**(f32 **)(obj_20 + 0x158) - *(f32 *)(obj_20 + 0x40) > 0.0f) off_z = -0.4375f;
                if (*(f32 *)(*(u8 **)(obj_20 + 0x158) + 8) - *(f32 *)(obj_20 + 0x48) < 0.0f) off_x = -0.4375f;
            }
            ((u32 *)ai)[5] |= 0x400;
            ai_interp_lookahead_pos(arg0);
            ai[0] += off_x;
            ai[2] += off_z;
            return;
        }
    }

fallback_path:
    ai_interp_lookahead_pos(arg0);
    ai2 = *(f32 **)(arg0 + 0x158);
    if (((s32 *)ai2)[0x18] < 0) {
        off_z = *(f32 *)(arg0 + 0x48) - ai2[2];
        off_x = *(f32 *)(arg0 + 0x40) - ai2[0];
        if (off_x * off_x + off_z * off_z >= 28.222656f || track_raycast_walls((f32 *)(arg0 + 0x40), (f32 *)ai2, NULL) == 0) {
            *(u32 *)((u8 *)ai2 + 0x60) = (0x357 - (u32)*((u8 *)ai + 0x3B)) + (s8)arg0[0xF0] * 0x14;
        } else {
            race_check_car_respawn(arg0);
            ai_interp_lookahead_pos(arg0);
            *(s32 *)(*(u8 **)(arg0 + 0x158) + 0x60) = 6000;
        }
    }

    if (((s32 *)ai)[0x1A] > 0) {
        u8 *col_car = (u8 *)((u32 *)ai)[0x24];
        if (col_car[0xC6] == 7) {
            ai2 = *(f32 **)(col_car + 0x158);
            if (*((u8 *)ai2 + 0x3D) < *((u8 *)ai + 0x3D)) {
                off_x = 0.625f;
                off_z = 0.625f;
                if (ai[0] - ai2[0] > 0.0f) off_z = -0.625f;
                if (ai[2] - ai2[2] > 0.0f) off_x = -off_z;
                ai[0] += off_x;
                ai[2] += off_z;
            }
        }
    }
}
