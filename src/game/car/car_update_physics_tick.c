/* @orig func_00143150 0x00143150 */
#include "ps2types.h"

/* The original keeps obj/flags/bVar24/0x6B0 in s3/s0/s2/s1 and dt/min(dt) in $f21/$f20 and uses no other
   callee-saved register; callees spill them into stack that 00139A40 later copies, so mirror it. */
register u32 __res_s4 __asm__("$20");
register u32 __res_s5 __asm__("$21");
register u32 __res_s6 __asm__("$22");
register u32 __res_s7 __asm__("$23");
register u32 __res_s8 __asm__("$30");
register f32 __res_f22 __asm__("$f22");
register f32 __res_f23 __asm__("$f23");
register f32 __res_f24 __asm__("$f24");
register f32 __res_f25 __asm__("$f25");
register f32 __res_f26 __asm__("$f26");
register f32 __res_f27 __asm__("$f27");
register f32 __res_f28 __asm__("$f28");
register f32 __res_f29 __asm__("$f29");
register f32 __res_f30 __asm__("$f30");
register f32 __res_f31 __asm__("$f31");

extern void car_update_fx(f32, s32, s32); /* func_0013F580 */
extern void car_update_wheel_offset_ramp(s32, f32); /* func_00142320 */
extern void car_collide_resolve(f32, s32, s32); /* func_00141500 */
extern void phys_body_integrate(f32, s32); /* func_00148760 */
extern void car_update_wheel_transforms(s32); /* func_00139910 */
extern void car_sample_wheel_ground(s32); /* func_00139A40 */
extern void phys_collider_step(s32, s32, s32); /* func_0014CC40 */
extern void car_respawn_at_node(s32); /* func_001361F0 */
extern void car_update_drivetrain(f32, f32, s32); /* func_001378D0 */
extern void car_update_chassis_physics(f32, s32); /* func_0013A6D0 */
extern void car_update_surface_fx_and_rumble(s32, f32, s32); /* func_001424C0 */
extern void fx_particle_compute_stage_rates(s32, void *); /* func_00172F70 */
extern void car_stunt_track_rotations(s32 state, f32 scale);   /* a0 = car, $f12 = scale */
extern s32 car_stunt_calc_score(s32); /* func_00137600 */
extern void hud_add_score(u8, s32); /* func_001D43D0 */
extern void car_on_stunt_land(s32, s32); /* func_00175F20 */
extern void phys_collider_query_ground(s32, s32); /* func_0014CFF0 */
extern u32 math_rand_next_b(void); /* func_00127E70 */
extern void phys_body_update_buoyancy(s32, f32); /* func_00147930 */
extern s32 ctos_pick_cue(s32, s32); /* func_00125B50 */
extern void stream_voice_enqueue(s32, s32, s32); /* func_00125200 */

extern s8 D_001EA710[];

#define PIN() __asm__ volatile("" :: "r"(iVar9), "r"(uVar3), "r"(bVar24), "r"(cVar1), "f"(dt), "f"(rf20))
#define PC(f) ({ PIN(); f; })
void car_update_physics_tick(f32 param_1, s32 param_2) {
    register s32 cVar1 __asm__("$17");   /* s1: lbu 0x6B0 before func_0013A6D0 */
    u8 bVar2;
    register u32 uVar3 __asm__("$16");   /* s0: obj->0x1C after the &= */
    u32 *puVar4;
    u32 uVar6;
    s32 lVar8;
    register s32 iVar9 __asm__("$19") = param_2;   /* s3: obj */
    s32 iVar10;
    s32 iVar12;
    s32 iVar14;
    u8 uVar15;
    register s32 bVar24 __asm__("$18");   /* s2 */
    register f32 dt __asm__("$f21") = param_1;
    register f32 rf20 __asm__("$f20");
    f32 fVar25, fVar26, fVar27, fVar28, fVar29, fVar30, fVar31, fVar32;
    u32 uStack_30[3];
    u32 uStack_20[3];
    u32 uStack_10[3];

    __asm__ volatile("" : "=r"(cVar1));   /* s1 = caller s1 until loaded */
    bVar24 = ((*(u32 *)(iVar9 + 0x9F4) & 0x10000000) != 0 && (u32)GP32(0x342C) < 0x51);
    rf20 = (dt <= 0.016666668f) ? dt : 0.016666668f;
    *(u32 *)(iVar9 + 0x1C) &= 0xFFFBFFFFU;
    uVar3 = *(u32 *)(iVar9 + 0x1C);
    GPF32(-0x700) += dt;
    if (*(f32 *)(iVar9 + 0xA38) > 0.0f) {
        fVar25 = *(f32 *)(iVar9 + 0xA38) - dt;
        *(f32 *)(iVar9 + 0xA38) = fVar25;
        if (fVar25 < 0.0f) {
            *(u32 *)(iVar9 + 0xA38) = 0;
        }
    }
    PC(car_update_fx)(dt, iVar9, bVar24);
    if (*(f32 *)(iVar9 + 0x918) != 0.0f &&
        (iVar10 = *(s32 *)(iVar9 + 0xC), *(f32 *)(iVar10 + 0x154) < 1.25f) &&
        *(s8 *)(iVar9 + 0x6B0) != 0) {
        s32 doAdd = 1;
        if (*(f32 *)(iVar9 + 0x50) < *(f32 *)(iVar9 + 0x6C)) {
            fVar25 = -(*(f32 *)(iVar10 + 0x134) * 13.677162f);
        } else if (-*(f32 *)(iVar9 + 0x50) > *(f32 *)(iVar9 + 0x6C)) {
            fVar25 = *(f32 *)(iVar10 + 0x134) * 13.677162f;
        } else {
            doAdd = 0;
            fVar25 = 0.0f;
        }
        if (doAdd) {
            if (*(s8 *)(iVar9 + 0x150) == 0) {
                fVar25 = -fVar25;
            }
            *(f32 *)(iVar10 + 0x10) += *(f32 *)(iVar10 + 0xB0) * fVar25;
            *(f32 *)(iVar10 + 0x14) += *(f32 *)(iVar10 + 0xB4) * fVar25;
            *(f32 *)(iVar10 + 0x18) += *(f32 *)(iVar10 + 0xB8) * fVar25;
        }
    }
    PC(car_update_wheel_offset_ramp)( iVar9, dt);
    PC(car_collide_resolve)(dt, iVar9, bVar24);
    iVar10 = *(s32 *)(iVar9 + 0x10);
    iVar14 = *(s32 *)(iVar9 + 0xC);
    *(u32 *)(iVar10 + 0x130) = *(u32 *)(iVar14 + 0xD0);
    *(u32 *)(iVar10 + 0x134) = *(u32 *)(iVar14 + 0xD4);
    *(u32 *)(iVar10 + 0x138) = *(u32 *)(iVar14 + 0xD8);
    *(u32 *)(iVar10 + 0x13C) = *(u32 *)(iVar14 + 0xDC);
    PC(phys_body_integrate)(dt, *(s32 *)(iVar9 + 0xC));
    PC(car_update_wheel_transforms)(iVar9);
    PC(car_sample_wheel_ground)(iVar9);
    if ((*(u32 *)(*(s32 *)(iVar9 + 0x10) + 0x1A0) & 0x8000000) != 0) {
        PC(phys_collider_step)(iVar9, *(s32 *)(iVar9 + 0x10), *(s32 *)(iVar9 + 0xC));
        PC(car_update_wheel_transforms)(iVar9);
        PC(car_sample_wheel_ground)(iVar9);
        iVar10 = *(s32 *)(iVar9 + 0xC);
        *(u32 *)(iVar10 + 0x40) = 0;
        *(u32 *)(iVar10 + 0x44) = 0;
        *(u32 *)(iVar10 + 0x48) = 0;
        *(u32 *)(iVar10 + 0x4C) = 0;
        *(u32 *)(iVar10 + 0x144) &= 0xFEFFFFFFU;
        if ((*(u32 *)(*(s32 *)(iVar9 + 0x10) + 0x1A0) & 0x8000000) != 0) {
            PC(car_respawn_at_node)(iVar9);
        }
    }
    fVar25 = *(f32 *)(*(s32 *)(iVar9 + 0xC) + 0x154);
    if (fVar25 > 3.754664f) {
        fVar25 = *(f32 *)(iVar9 + 0x930) - 0.009375f;
    } else {
        fVar25 = *(f32 *)(iVar9 + 0x930) - (fVar25 / 3.754664f) * 0.009375f;
    }
    *(u32 *)(*(s32 *)(iVar9 + 0xC) + 0xF0) = 0;
    *(f32 *)(*(s32 *)(iVar9 + 0xC) + 0xF4) = fVar25;
    *(u32 *)(*(s32 *)(iVar9 + 0xC) + 0xF8) = 0;
    *(u32 *)(*(s32 *)(iVar9 + 0xC) + 0xFC) = 0x3F800000;
    *(u32 *)(iVar9 + 0x1C) &= 0xEBFFFFFFU;
    PC(car_update_drivetrain)(*(f32 *)(*(s32 *)(iVar9 + 0xC) + 0x154), dt, iVar9);
    iVar10 = *(s32 *)(iVar9 + 0xC);
    iVar14 = *(s32 *)(iVar9 + 0x10);
    /* orig: mul x0, mul x1, adda (x0 + x1), madd + x2 */
    *(f32 *)(iVar9 + 0xA10) =
        (*(f32 *)(iVar14 + 0x120) * *(f32 *)(iVar10 + 0xB0) +
         *(f32 *)(iVar14 + 0x124) * *(f32 *)(iVar10 + 0xB4)) +
        *(f32 *)(iVar14 + 0x128) * *(f32 *)(iVar10 + 0xB8);
    fVar25 = *(f32 *)(iVar10 + 0xD4) - *(f32 *)(iVar14 + 0x78);
    *(f32 *)(iVar9 + 0xA0C) = fVar25;
    if (fVar25 > 0.3125f) {
        *(u32 *)(iVar14 + 0x1A0) &= ~8U;
    } else {
        *(u32 *)(iVar14 + 0x1A0) |= 8U;
    }
    *(u32 *)(iVar14 + 0x1E8) = (*(s8 *)(iVar9 + 0x6B0) != 0 || *(f32 *)(iVar10 + 0xB4) > 0.707f) ? 1 : 0;
    *(u8 *)(iVar9 + 0xA2C) = 0;
    *(u8 *)(iVar9 + 0xA2D) = 0;
    PIN(); (**(void (***)(f32, s32, s32, s32))(iVar9 + 0x10))(dt, iVar9, iVar14, iVar10);
    if (*(s16 *)(iVar14 + 0xF0) != 0) {
        if (*(s8 *)(iVar14 + 0xF3) == 7) {
            *(u8 *)(iVar9 + 0xA2C) |= 0x10;
        }
        if (*(s8 *)(iVar14 + 0xF3) == 0x12) {
            *(u8 *)(iVar9 + 0xA2D) |= 0x10;
        }
    }
    cVar1 = *(u8 *)(iVar9 + 0x6B0);
    PC(car_update_chassis_physics)(dt, iVar9);
    PC(car_update_surface_fx_and_rumble)( iVar9, dt, bVar24);
    if ((*(u8 *)(iVar9 + 0xA2C) & 0xFF) == 0) {
        if (*(f32 *)(iVar9 + 0xA30) < 0.7f) {
            *(u32 *)(iVar9 + 0x1C) &= 0xFFEFFFFFU;
        }
    } else {
        *(u32 *)(iVar9 + 0x1C) |= 0x100000U;
    }
    if ((*(u32 *)(iVar9 + 0x9F4) & 2) != 0) {
        *(u32 *)(*(s32 *)(iVar9 + 0xC) + 0x144) &= 0xBFFFFFFFU;
    }
    if ((*(u32 *)(iVar9 + 0x9F4) & 0x800) == 0) {
        if (*(s8 *)(iVar9 + 0x6B0) == 0 && *(s32 *)(iVar9 + 0x74) != 1) {
            *(u32 *)(*(s32 *)(iVar9 + 0xC) + 0x170) = 0;
        } else {
            *(u32 *)(*(s32 *)(iVar9 + 0xC) + 0x170) = *(u32 *)(iVar9 + 0xA48);
        }
        if ((*(u32 *)(iVar9 + 0x9F4) & 0x1000) != 0) {
            uStack_30[0] = 0x3DCCCCCD;
            uStack_30[1] = 0;
            uStack_30[2] = 0;
            s32 p1 = *(s32 *)(iVar9 + 0x9D4);
            *(u32 *)(p1 + 0x10) = 0x3C800000;
            *(u32 *)(p1 + 0x1C) = 0x3DCCCCCD;
            *(u32 *)(p1 + 0x28) = 0x3DCCCCCD;
            *(u32 *)(p1 + 0x34) = 0x3DCCCCCD;
            *(u32 *)(p1 + 0x20) = 0;
            *(u32 *)(p1 + 0x2C) = 0;
            *(u32 *)(p1 + 0x38) = 0;
            PC(fx_particle_compute_stage_rates)(p1, uStack_30);
            s32 p2 = *(s32 *)(iVar9 + 0x9D8);
            *(u32 *)(p2 + 0x10) = 0x3C800000;
            *(u32 *)(p2 + 0x1C) = 0x3DCCCCCD;
            *(u32 *)(p2 + 0x28) = 0x3DCCCCCD;
            *(u32 *)(p2 + 0x34) = 0x3DCCCCCD;
            *(u32 *)(p2 + 0x20) = 0;
            *(u32 *)(p2 + 0x2C) = 0;
            *(u32 *)(p2 + 0x38) = 0;
            PC(fx_particle_compute_stage_rates)(p2, uStack_30);
        }
        *(u32 *)(iVar9 + 0x9F4) &= 0xFFFFEFFFU;
    } else {
        *(u32 *)(*(s32 *)(iVar9 + 0xC) + 0x170) = 0;
        *(u32 *)(iVar9 + 0x1C) |= 0x4000000U;
        *(u32 *)(iVar9 + 0x9F4) |= 0x1000U;
    }
    if ((*(u32 *)(iVar9 + 0x9F4) & 0x1000) != 0) {
        s32 doUpdate = 0;
        if ((*(u32 *)(iVar9 + 0x9F4) & 0x40000) == 0) {
            if (*(f32 *)(iVar9 + 0xB00) > 0.0f) {
                fVar25 = *(f32 *)(iVar9 + 0xB00) - dt * 2.0f;
                *(f32 *)(iVar9 + 0xB00) = fVar25;
                if (fVar25 <= 0.0f) {
                    uStack_10[0] = 0x3DCCCCCD;
                    uStack_10[1] = 0;
                    uStack_10[2] = 0;
                    s32 p1 = *(s32 *)(iVar9 + 0x9D4);
                    *(u32 *)(p1 + 0x10) = 0x3C800000;
                    *(u32 *)(p1 + 0x1C) = 0x3DCCCCCD;
                    *(u32 *)(p1 + 0x28) = 0x3DCCCCCD;
                    *(u32 *)(p1 + 0x34) = 0x3DCCCCCD;
                    *(u32 *)(p1 + 0x20) = 0;
                    *(u32 *)(p1 + 0x2C) = 0;
                    *(u32 *)(p1 + 0x38) = 0;
                    PC(fx_particle_compute_stage_rates)(p1, uStack_10);
                    s32 p2 = *(s32 *)(iVar9 + 0x9D8);
                    *(u32 *)(p2 + 0x10) = 0x3C800000;
                    *(u32 *)(p2 + 0x1C) = 0x3DCCCCCD;
                    *(u32 *)(p2 + 0x28) = 0x3DCCCCCD;
                    *(u32 *)(p2 + 0x34) = 0x3DCCCCCD;
                    *(u32 *)(p2 + 0x20) = 0;
                    *(u32 *)(p2 + 0x2C) = 0;
                    *(u32 *)(p2 + 0x38) = 0;
                    PC(fx_particle_compute_stage_rates)(p2, uStack_10);
                    *(u32 *)(iVar9 + 0xB00) = 0;
                }
            }
            fVar25 = *(f32 *)(iVar9 + 0xB00);
            if (fVar25 < 1.0f && fVar25 > 0.0f) {
                fVar27 = 0.1f - fVar25 * 0.1f;
                fVar26 = fVar25 * 0.15f + 0.1f;
                fVar25 = fVar25 * 0.015625f + 0.015625f;
                doUpdate = 1;
            }
        } else {
            /* orig 001437E0..00143B14: rising past 1.0 clamps unconditionally; otherwise the ramp only updates
               while 0 < B00 < 1 (strict), re-read from memory. */
            s32 clampB00 = 0;
            if (*(f32 *)(iVar9 + 0xB00) < 1.0f) {
                fVar25 = *(f32 *)(iVar9 + 0xB00) + dt * 2.0f;
                *(f32 *)(iVar9 + 0xB00) = fVar25;
                if (!(fVar25 <= 1.0f)) {
                    clampB00 = 1;
                }
            } else if (GP32(-0x7C8) != (s32)*(s8 *)(iVar9 + 0xADC)) {
                clampB00 = 1;
            }
            if (clampB00) {
                fVar26 = 0.25f;
                fVar27 = 0.0f;
                fVar25 = 0.03125f;
                *(u32 *)(iVar9 + 0xB00) = 0x3F800000;
                doUpdate = 1;
            } else {
                fVar25 = *(f32 *)(iVar9 + 0xB00);
                if (fVar25 < 1.0f && fVar25 > 0.0f) {
                    fVar27 = 0.1f - fVar25 * 0.1f;
                    fVar26 = fVar25 * 0.15f + 0.1f;
                    fVar25 = fVar25 * 0.015625f + 0.015625f;
                    doUpdate = 1;
                }
            }
        }
        if (doUpdate) {
            lVar8 = *(s8 *)(iVar9 + 0xADC);
            if (lVar8 > 5) lVar8 = 5;
            iVar10 = lVar8 * 6;
            uStack_20[0] = 0x3D99999A;
            uStack_20[1] = 0x3D99999A;
            uStack_20[2] = 0;
            fVar28 = (D_001EA710[iVar10] != 0) ? fVar26 : fVar27;
            fVar29 = (D_001EA710[iVar10 + 1] != 0) ? fVar26 : fVar27;
            fVar30 = (D_001EA710[iVar10 + 2] != 0) ? fVar26 : fVar27;
            s32 p1 = *(s32 *)(iVar9 + 0x9D4);
            s32 p2 = *(s32 *)(iVar9 + 0x9D8);
            *(f32 *)(p1 + 0x1C) = fVar28;
            *(f32 *)(p1 + 0x28) = fVar29;
            *(f32 *)(p1 + 0x34) = fVar30;
            *(f32 *)(p2 + 0x1C) = fVar28;
            *(f32 *)(p2 + 0x28) = fVar29;
            *(f32 *)(p2 + 0x34) = fVar30;
            fVar28 = (D_001EA710[iVar10 + 3] != 0) ? fVar26 : fVar27;
            fVar29 = (D_001EA710[iVar10 + 4] != 0) ? fVar26 : fVar27;
            if (D_001EA710[iVar10 + 5] == 0) fVar26 = fVar27;
            *(f32 *)(p1 + 0x20) = fVar28;
            *(f32 *)(p1 + 0x2C) = fVar29;
            *(f32 *)(p1 + 0x38) = fVar26;
            *(f32 *)(p2 + 0x20) = fVar28;
            *(f32 *)(p2 + 0x2C) = fVar29;
            *(f32 *)(p2 + 0x38) = fVar26;
            *(f32 *)(p1 + 0x10) = fVar25;
            *(f32 *)(p2 + 0x10) = fVar25;
            PC(fx_particle_compute_stage_rates)(p1, uStack_20);
            PC(fx_particle_compute_stage_rates)(p2, uStack_20);
        }
        GP32(-0x7C8) = (s32)*(s8 *)(iVar9 + 0xADC);
    }
    fVar25 = *(f32 *)(iVar9 + 0xA0C);
    if (fVar25 > 1.875f || (*(u32 *)(iVar9 + 0x1C) & 0x2000000) != 0) {
        *(u32 *)(*(s32 *)(iVar9 + 0xC) + 0x158) = 0x40411B58;
    } else if (fVar25 < 1.25f) {
        *(u32 *)(*(s32 *)(iVar9 + 0xC) + 0x158) = 0x4080BCE5;
    } else {
        *(f32 *)(*(s32 *)(iVar9 + 0xC) + 0x158) = (1.0f - (1.875f - fVar25) / 0.625f) * -1.0057645f + 4.0230584f;
    }
    iVar10 = *(s32 *)(iVar9 + 0xC);
    *(f32 *)(iVar10 + 0x160) = *(f32 *)(iVar10 + 0x164) * *(f32 *)(iVar10 + 0x158);
    *(f32 *)(iVar10 + 0x114) = -*(f32 *)(iVar10 + 0x160);
    PIN(); (**(void (**)(f32, s32))(iVar10 + 0x140))(rf20, iVar10);
    if ((*(u32 *)(iVar9 + 0x9F4) & 0x800) != 0) {
        s32 clearStunt = 1;
        if ((*(u32 *)(iVar9 + 0x1C) & 0x100000) == 0 &&
            (*(f32 *)(*(s32 *)(iVar9 + 0x10) + 0x74) >= 0.1f || *(f32 *)(iVar9 + 0xA10) >= -0.707f)) {
            if ((*(u32 *)(iVar9 + 0x9F4) & 0x20000) == 0) {
                iVar10 = *(s32 *)(iVar9 + 0xC);
                /* orig (00143CE0): mula/madd/adda chain = ((88*C8 + (84*C4 + 80*C0)) + 8C*CC) */
                *(f32 *)(iVar9 + 0xA1C) +=
                    ((*(f32 *)(iVar10 + 0x88) * *(f32 *)(iVar10 + 0xC8) +
                      (*(f32 *)(iVar10 + 0x84) * *(f32 *)(iVar10 + 0xC4) +
                       *(f32 *)(iVar10 + 0x80) * *(f32 *)(iVar10 + 0xC0))) +
                     *(f32 *)(iVar10 + 0x8C) * *(f32 *)(iVar10 + 0xCC)) * dt;
                *(f32 *)(iVar9 + 0xA20) +=
                    ((*(f32 *)(iVar10 + 0x88) * *(f32 *)(iVar10 + 0xA8) +
                      (*(f32 *)(iVar10 + 0x84) * *(f32 *)(iVar10 + 0xA4) +
                       *(f32 *)(iVar10 + 0x80) * *(f32 *)(iVar10 + 0xA0))) +
                     *(f32 *)(iVar10 + 0x8C) * *(f32 *)(iVar10 + 0xAC)) * dt;
            } else {
                iVar10 = *(s32 *)(iVar9 + 0xC);
                /* orig (00143C94): ((88*AF8 + (80*AF0 + 84*AF4)) + 8C*AFC) */
                *(f32 *)(iVar9 + 0xA24) +=
                    ((*(f32 *)(iVar10 + 0x88) * *(f32 *)(iVar9 + 0xAF8) +
                      (*(f32 *)(iVar10 + 0x80) * *(f32 *)(iVar9 + 0xAF0) +
                       *(f32 *)(iVar10 + 0x84) * *(f32 *)(iVar9 + 0xAF4))) +
                     *(f32 *)(iVar10 + 0x8C) * *(f32 *)(iVar9 + 0xAFC)) * dt;
            }
            PC(car_stunt_track_rotations)(iVar9, 0.95f);   /* 0x3F733333 */
            if (*(s8 *)(iVar9 + 0x6B0) == 0) {
                if (*(s16 *)(*(s32 *)(iVar9 + 0x10) + 0xF0) != 0 && *(f32 *)(iVar9 + 0xAE0) == 0.0f) {
                    *(u32 *)(iVar9 + 0xAE0) = 0x3F000000;
                }
            } else {
                if (*(s8 *)(iVar9 + 0x6B0) == 15 && cVar1 != 15) {
                    PC(car_stunt_track_rotations)(iVar9, 0.85f);   /* 0x3F59999A */
                    *(s32 *)(iVar9 + 0xA28) = PC(car_stunt_calc_score)(iVar9);
                    if (*(s32 *)(iVar9 + 0xA28) != 0) {
                        if (*(s8 *)(*(s32 *)(iVar9 + 0xA08) + 0xC6) == 1) {
                            bVar2 = **(u8 **)(*(s32 *)(iVar9 + 0xA08) + 0x158);
                            if (*(s32 *)(GP32(0xAD0) + 0x2C) == 0) {
                                iVar10 = ((u32)bVar2 * 0x18 - (u32)bVar2) * 4;
                                *(s32 *)(&GP8(0xC28) + iVar10) += 1;
                                *(s32 *)(&GP8(0xC2C) + iVar10) += *(s32 *)(iVar9 + 0xA28);
                            }
                            PC(hud_add_score)(bVar2, *(s32 *)(iVar9 + 0xA28));
                        }
                        *(u32 *)(iVar9 + 0xA3C) = 0x3E4CCCCD;
                    }
                    *(u32 *)(iVar9 + 0x9F4) &= 0xFFFFF7FFU;
                    *(u32 *)(iVar9 + 0xB00) = 0;
                    *(u32 *)(iVar9 + 0xA1C) = 0;
                    *(u32 *)(iVar9 + 0xA20) = 0;
                    *(u32 *)(iVar9 + 0xA24) = 0;
                    *(u8 *)(iVar9 + 0xADC) = 0;
                }
                *(u32 *)(iVar9 + 0xAE0) = 0;
            }
            if (*(f32 *)(iVar9 + 0xAE0) <= 0.0f ||
                (*(f32 *)(iVar9 + 0xAE0) -= dt, *(f32 *)(iVar9 + 0xAE0) > 0.0f)) {
                clearStunt = 0;
            }
        }
        if (clearStunt) {
            lVar8 = PC(car_stunt_calc_score)(iVar9);
            if (lVar8 > 0) {
                PC(car_on_stunt_land)(*(s32 *)(iVar9 + 0xA08), -lVar8);
            }
            *(u32 *)(iVar9 + 0xAE0) = 0;
            *(u8 *)(iVar9 + 0xADC) = 0;
            *(u32 *)(iVar9 + 0x9F4) &= 0xFFFFF7FFU;
            *(u32 *)(iVar9 + 0xB00) = 0;
            *(u32 *)(iVar9 + 0xA1C) = 0;
            *(u32 *)(iVar9 + 0xA20) = 0;
            *(u32 *)(iVar9 + 0xA24) = 0;
        }
    }
    if (GP32(0xBC8) < 0xE10) {
        *(u32 *)(*(s32 *)(iVar9 + 0xC) + 0x68) = 0;
        *(u32 *)(*(s32 *)(iVar9 + 0xC) + 0x60) = 0;
    }
    PC(phys_collider_query_ground)(*(s32 *)(iVar9 + 0x10), *(s32 *)(iVar9 + 0xC) + 0xD0);
    if ((*(u32 *)(*(s32 *)(iVar9 + 0x10) + 0x1A0) & 0x8000000) != 0) {
        PC(phys_collider_step)(iVar9, *(s32 *)(iVar9 + 0x10), *(s32 *)(iVar9 + 0xC));
        PC(car_update_wheel_transforms)(iVar9);
        PC(car_sample_wheel_ground)(iVar9);
        iVar10 = *(s32 *)(iVar9 + 0xC);
        *(u32 *)(iVar10 + 0x40) = 0;
        *(u32 *)(iVar10 + 0x44) = 0;
        *(u32 *)(iVar10 + 0x48) = 0;
        *(u32 *)(iVar10 + 0x4C) = 0;
        *(u32 *)(iVar10 + 0x144) &= 0xFEFFFFFFU;
        if ((*(u32 *)(*(s32 *)(iVar9 + 0x10) + 0x1A0) & 0x8000000) != 0) {
            PC(car_respawn_at_node)(iVar9);
        }
    }
    if ((*(u32 *)(iVar9 + 0x9F4) & 0x40000000) != 0) {
        s32 pC = *(s32 *)(iVar9 + 0xC);
        f32 sc = -*(f32 *)(*(s32 *)(iVar9 + 0x10) + 0x18);
        iVar10 = (u32)**(u8 **)(*(s32 *)(iVar9 + 0xA08) + 0x158) * 0x10;
        *(f32 *)(pC + 0xD0) = *(f32 *)(pC + 0xC0) * sc + *(f32 *)(&GP8(-0x7C0) + iVar10);
        *(f32 *)(pC + 0xD8) = *(f32 *)(pC + 0xC8) * sc + *(f32 *)(&GP8(-0x7B8) + iVar10);
        *(u32 *)(pC + 0x60) = 0;
        *(u32 *)(pC + 0x68) = 0;
        f32 v64 = *(f32 *)(pC + 0x64);
        *(f32 *)(pC + 0x154) = __builtin_fabsf(v64);   /* abs.s */
    }
    iVar10 = *(s32 *)(iVar9 + 0xC);
    for (s32 k = 0; k < 16; k++) {
        *(u32 *)(iVar9 + 0xA60 + k * 4) = *(u32 *)(iVar10 + 0xA0 + k * 4);
    }
    if (*(s8 *)(iVar9 + 0x6B0) == 15) {
        if (*(f32 *)(iVar9 + 0x918) == 0.0f || (rf20 = *(f32 *)(iVar10 + 0x154), rf20 <= 3.754664f)) {
            rf20 = (*(f32 *)(iVar9 + 0x140) * 0.001875f) / *(f32 *)(*(s32 *)(iVar9 + 0x7C) + 4);
        } else if (rf20 > 7.509328f) {
            rf20 = 0.00375f;
        } else {
            rf20 = ((rf20 - 3.754664f) * 0.001875f) / 3.754664f + 0.001875f;
        }
        for (s32 k = 0; k < 3; k++) {
            uVar6 = (PC(math_rand_next_b)() & 0x7FFFFF) | 0x3F800000;
            *(f32 *)(iVar10 + 0xD0 + k * 4) += rf20 * (1.0f - (*(f32 *)&uVar6 - 1.0f) * 2.0f);
        }
    }
    if (*(f32 *)(iVar9 + 0xAA0) != 0.0f) {
        /* orig: ((770 + 774) + 778) + 77C, then AA0 * (0.25 * sum) */
        fVar32 = *(f32 *)(iVar9 + 0xAA0) *
                 (0.25f * (*(f32 *)(iVar9 + 0x77C) +
                           (*(f32 *)(iVar9 + 0x778) + (*(f32 *)(iVar9 + 0x770) + *(f32 *)(iVar9 + 0x774)))));
        for (iVar10 = 0; iVar10 < 4; iVar10++) {
            fVar25 = *(f32 *)(iVar9 + 0x770 + iVar10 * 4) - fVar32;
            if (fVar25 < 0.0f) {
                *(f32 *)(iVar9 + 0x4B4 + iVar10 * 0x40) += fVar25;
            }
        }
        s32 pC = *(s32 *)(iVar9 + 0xC);
        /* vmulx.xyzw + vadd.xyzw: all four lanes, w included */
        for (s32 k = 0; k < 4; k++)
            *(f32 *)(pC + 0xD0 + k * 4) = (*(f32 *)(pC + 0xB0 + k * 4) * -fVar32) + *(f32 *)(pC + 0xD0 + k * 4);
    }
    {   /* jalr *(vt+4) with a0 = obj, a1 = vt = obj->0x14, $f12 = dt */
        s32 vt = *(s32 *)(iVar9 + 0x14);
        PIN(); (**(void (**)(f32, s32, s32))(vt + 4))(dt, iVar9, vt);
    }
    iVar10 = *(s32 *)(iVar9 + 0xC);
    for (s32 k = 0; k < 16; k++) {
        *(u32 *)(iVar10 + 0xA0 + k * 4) = *(u32 *)(iVar9 + 0xA60 + k * 4);
    }
    {   /* 0014436C..00144420: wheel contact flags 0xA2E - remove the velocity (+0x60) along the axis at +0xC0 when both
           0xC bits are set, else along +0xA0 when both 0xC0 bits are set. vmul.xyz, vaddy.x, vaddz.x, vmulx.xyzw, vsub.xyzw:
           the subtraction covers w too. */
        u32 cf = *(u8 *)(iVar9 + 0xA2E);
        f32 *axis = NULL;
        if ((cf & 0xC) == 0xC) {
            axis = (f32 *)(iVar10 + 0xC0);
        } else if ((cf & 0xC0) == 0xC0) {
            axis = (f32 *)(iVar10 + 0xA0);
        }
        if (axis != NULL) {
            f32 *vel = (f32 *)(iVar10 + 0x60);
            f32 d = (vel[0] * axis[0] + vel[1] * axis[1]) + vel[2] * axis[2];
            f32 tmp[4];
            for (s32 k = 0; k < 4; k++) tmp[k] = axis[k] * d;
            for (s32 k = 0; k < 4; k++) vel[k] = vel[k] - tmp[k];
        }
    }
    cVar1 = *(u8 *)(iVar9 + 0x6B0);
    f32 abs758 = *(f32 *)(iVar9 + 0x758);
    if (abs758 < 0.0f) abs758 = -abs758;
    f32 abs75c = *(f32 *)(iVar9 + 0x75C);
    if (abs75c < 0.0f) abs75c = -abs75c;
    if (cVar1 != 15 || *(f32 *)(iVar10 + 0x154) >= 0.1875f || *(f32 *)(iVar10 + 0x150) >= 0.3926991f ||
        abs758 >= 0.3926991f || abs75c >= 0.3926991f || *(f32 *)(iVar10 + 0x16C) >= 1824.1144f) {
        *(u32 *)(iVar9 + 0xAA8) = 0x3F800000;
    } else if (*(f32 *)(iVar9 + 0xAA8) > 0.0f) {
        fVar32 = *(f32 *)(iVar9 + 0xAA8) - dt;
        *(f32 *)(iVar9 + 0xAA8) = (fVar32 < 0.0f) ? 0.0f : fVar32;
    } else {
        for (s32 k = 0; k < 4; k++) {
            *(u32 *)(iVar10 + 0x60 + k * 4) = 0;
            *(u32 *)(iVar10 + 0x80 + k * 4) = 0;
        }
        *(u8 *)(iVar9 + 0x150) = 0xFF;
    }
    puVar4 = *(u32 **)(iVar9 + 0xC);
    puVar4[0] = 0; puVar4[1] = 0; puVar4[2] = 0; puVar4[3] = 0;
    puVar4[8] = puVar4[4]; puVar4[9] = puVar4[5]; puVar4[10] = puVar4[6]; puVar4[11] = puVar4[7];
    puVar4[4] = 0; puVar4[5] = 0; puVar4[6] = 0; puVar4[7] = 0;
    puVar4[16] = 0; puVar4[17] = 0; puVar4[18] = 0; puVar4[19] = 0;
    if ((puVar4[0x51] & 0x80000000U) != 0) {
        puVar4[12] = 0; puVar4[13] = 0; puVar4[14] = 0; puVar4[15] = 0;
        puVar4[0x51] &= 0x7FFFFFFFU;
    }
    PC(phys_body_update_buoyancy)( iVar9, dt);
    for (uVar6 = 0; (s32)uVar6 < 4; uVar6++) {
        iVar14 = uVar6 * 4 + iVar9;
        iVar10 = *(s32 *)(iVar14 + 0x8F4);
        if (iVar10 != 0) {
            iVar12 = iVar9 + uVar6 * 0x40;
            for (s32 k = 0; k < 4; k++) {
                *(u32 *)(iVar10 + 0x10 + k * 4) = *(u32 *)(iVar12 + 0x800 + k * 4);
                *(u32 *)(iVar10 + 0x20 + k * 4) = *(u32 *)(iVar12 + 0x7E0 + k * 4);
            }
            *(u32 *)(iVar10 + 0x34) = *(u32 *)(iVar14 + 0x6E0);
            uVar15 = (*(s32 *)(iVar14 + 0x270) != 0) ? *(u8 *)(*(s32 *)(iVar14 + 0x270) + 10) : 0;
            *(u8 *)(iVar10 + 0x38) = uVar15;
            *(u8 *)(iVar10 + 0x30) = *(u8 *)(iVar14 + 0x2B0);
            *(u8 *)(iVar10 + 0x31) = (((1U << (uVar6 & 0x1F)) & *(u8 *)(iVar9 + 0x6B0)) != 0) ? 2 : 0;
            *(u32 *)(iVar10 + 0x624) = *(u32 *)(iVar14 + 0x8D0);
        }
    }
    fVar32 = *(f32 *)(*(s32 *)(iVar9 + 0x10) + 0x78);
    if (*(f32 *)(*(s32 *)(iVar9 + 0xC) + 0xD4) < fVar32 && (*(u32 *)(iVar9 + 0x1C) & 0x100000) == 0) {
        *(f32 *)(*(s32 *)(iVar9 + 0xC) + 0xD4) = fVar32;
    }
    if ((*(u32 *)(*(s32 *)(iVar9 + 0x10) + 0x1A0) & 0x8000000) != 0) {
        PC(car_respawn_at_node)(iVar9);
    }
    if ((*(u32 *)(iVar9 + 0x1C) & 0x100000) != 0) {
        fVar32 = *(f32 *)(iVar9 + 0xA30) - dt;
        *(f32 *)(iVar9 + 0xA30) = fVar32;
        if (fVar32 < 0.0f) {
            *(u32 *)(iVar9 + 0x1C) &= 0xFFEFFFFFU;
            *(u32 *)(iVar9 + 0xA30) = 0x3F800000;
            PC(car_respawn_at_node)(iVar9);
        }
    }
    if (*(s8 *)(iVar9 + 0xA2D) != 0) {
        PC(car_respawn_at_node)(iVar9);
    }
    if (*(f32 *)(iVar9 + 0xA3C) > 0.0f) {
        fVar25 = *(f32 *)(iVar9 + 0xA3C) - dt;
        *(f32 *)(iVar9 + 0xA3C) = fVar25;
        if (fVar25 <= 0.0f) {
            PC(car_on_stunt_land)(*(s32 *)(iVar9 + 0xA08), *(s32 *)(iVar9 + 0xA28));
            *(u32 *)(iVar9 + 0xA3C) = 0;
            *(u32 *)(iVar9 + 0xA28) = 0;
        }
    }
    *(u8 *)(iVar9 + 0xA14) = 0;
    *(u8 *)(iVar9 + 0xA15) = 0;
    if ((uVar3 & 0x2000000) == 0 && (*(u32 *)(iVar9 + 0x1C) & 0x2000000) != 0 &&
        *(s8 *)(*(s32 *)(iVar9 + 0xA08) + 0xC6) == 1) {
        lVar8 = PC(ctos_pick_cue)(0x4B, 0xF);
        if (lVar8 >= 0) {
            PC(stream_voice_enqueue)(lVar8, *(s32 *)(iVar9 + 0xA08), 1);
        }
    }
    *(s32 *)(iVar9 + 0xA54) += 1;
    *(f32 *)(iVar9 + 0xA50) += *(f32 *)(*(s32 *)(iVar9 + 0xC) + 0x154);
    if (*(s32 *)(iVar9 + 0xA54) == 4) {
        *(u32 *)(iVar9 + 0xA54) = 0;
        fVar32 = *(f32 *)(iVar9 + 0xA50) * 0.25f;
        *(f32 *)(iVar9 + 0xA4C) = fVar32;
        {
            union { u32 u; f32 f; } c0 = { 0x3EC03D22u }, c1 = { 0x3D19CA81u };
            if (!(fVar32 <= *(f32 *)(iVar9 + 0x16C) - c0.f)) {
                *(f32 *)(iVar9 + 0xA4C) = *(f32 *)(iVar9 + 0xA4C) + c1.f;
            }
        }
        if (!(*(f32 *)(iVar9 + 0xA4C) <= *(f32 *)(iVar9 + 0x16C))) {
            *(f32 *)(iVar9 + 0xA4C) = *(f32 *)(iVar9 + 0x16C);
        }
        *(u32 *)(iVar9 + 0xA50) = 0;
    }
    *(u32 *)(iVar9 + 0x9F4) &= 0xEFFFFFFFU;   /* always, at function exit */
    PIN();
}
