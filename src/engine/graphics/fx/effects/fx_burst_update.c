/* @orig func_001A8BD0 0x001A8BD0 */
#include "ps2types.h"

// Forward declarations of callees
extern s32 math_rand_next_a(void); /* func_00127ED0 */
extern void fx_obj_emit_particle(s32 a0, s32 a1, f32 *a2, void *a3); /* func_00130510 */
extern void phys_body_add_force(void *dst, const void *src); /* naked: *dst += *src (VU0 vadd) */
extern f32 track_query_ground(u16 **pLastPoly, f32 *pos, f32 *outNormal); /* func_00162670 */
extern s32 actor_list_head(void); /* func_0016BCC0 */

// Global lookup table (sine table accessed via gp)
#define D_00000954 ((const f32 *)GP32(0x954))

typedef struct Vec4 {
    f32 x, y, z, w;
} Vec4;

/*
 * func_001A8BD0 - Updates shockwave/explosion state, performs radius checks
 * and applies impulses/damage to nearby entities or cars, then generates vertex/mesh
 * ring data using a trigonometric lookup table.
 */
void fx_burst_update(f32 dt, u8 *obj) {
    s32 i, j;
    f32 radHalf;
    f32 angleStep;

    // Vector integration: obj->pos (0x40) += obj->vel (0x50) * dt
    Vec4 *pos = (Vec4 *)(obj + 0x40);
    Vec4 *vel = (Vec4 *)(obj + 0x50);
    pos->x += vel->x * dt;
    pos->y += vel->y * dt;
    pos->z += vel->z * dt;
    pos->w += vel->w * dt;

    // Check flag 0x40000000 and timer at 0x1ec
    if ((*(u32 *)(obj + 0x4) & 0x40000000) && (*(s32 *)(obj + 0x1E8) != 0)) {
        f32 timer = *(f32 *)(obj + 0x1EC) - dt;
        *(f32 *)(obj + 0x1EC) = timer;
        if (timer <= 0.0f) {
            *(u32 *)(obj + 0x1EC) = *(u32 *)(obj + 0x1F0);
            for (i = 0; i < 40; i++) {
                Vec4 *vtx = (Vec4 *)(*(u8 **)(obj + 0x9C) + i * 0x30);
                Vec4 pt = *vtx;
                u8 buf[16];

                u32 rnd1 = (u32)math_rand_next_a();
                union { u32 u; f32 f; } rb1; rb1.u = (rnd1 & 0x7FFFFF) | 0x3F800000; f32 fRnd1 = rb1.f - 1.0f; /* mtc1: bit pattern, not a numeric cast */
                pt.x += *(f32 *)(obj + 0x1F4) * (1.0f - fRnd1 * 2.0f);

                u32 rnd2 = (u32)math_rand_next_a();
                union { u32 u; f32 f; } rb2; rb2.u = (rnd2 & 0x7FFFFF) | 0x3F800000; f32 fRnd2 = rb2.f - 1.0f; /* mtc1: bit pattern, not a numeric cast */
                pt.z += *(f32 *)(obj + 0x1F4) * (1.0f - fRnd2 * 2.0f);

                fx_obj_emit_particle(*(s32 *)(obj + 0x1E8), 0x21, (f32 *)&pt, buf);
            }
        }
    }

    // Check interaction intensity at 0x200
    if (*(f32 *)(obj + 0x200) > 0.0f) {
        s32 ent = actor_list_head();
        radHalf = *(f32 *)(obj + 0x60) * 0.5f;

        for (; ent != 0; ent = *(s32 *)(ent + 0xA0)) {
            if (*(u16 *)(ent + 0xC0) == *(u16 *)(obj + 0x1F8)) continue;
            if (*(u8 *)(ent + 0xC8) == *(u8 *)(obj + 0x1FA)) continue;
            if (*(u8 *)(ent + 0xC6) == 2 && (*(u32 *)(ent + 0xF0) & 4)) continue;

            s32 subEnt = *(s32 *)(ent + 0xA8);
            if (subEnt != 0 &&
                !(*(u32 *)(*(s32 *)(subEnt + 0xC) + 0x144) & 1) &&
                !(*(u32 *)(subEnt + 0x1C) & 0x400000) &&
                (!(*(u32 *)(subEnt + 0x1C) & 0x1000000) || !(*(u32 *)(subEnt + 0x9F4) & 0x2000))) {

                Vec4 diff;
                Vec4 *entPos = (Vec4 *)(*(s32 *)(subEnt + 0xC) + 0xD0);
                diff.x = entPos->x - pos->x;
                diff.y = entPos->y - pos->y;
                diff.z = entPos->z - pos->z;
                diff.w = entPos->w - pos->w;

                f32 distSq = diff.x * diff.x + diff.y * diff.y + diff.z * diff.z;
                f32 dist = __builtin_sqrtf(distSq);

                if (dist > 1e-6f) {
                    f32 invDist = 1.0f / dist;
                    diff.x *= invDist;
                    diff.y *= invDist;
                    diff.z *= invDist;
                    diff.w *= invDist;
                }

                f32 subRadius = *(f32 *)(*(s32 *)(subEnt + 0x10) + 0x1A8);
                if (dist < subRadius + *(f32 *)(obj + 0x64) + radHalf) {
                    f32 carY = *(f32 *)(*(s32 *)(subEnt + 0xC) + 0xD4);
                    if (pos->y <= carY + subRadius &&
                        carY - subRadius < pos->y + *(f32 *)(obj + 0x6C) + 0.125f) {

                        Vec4 force;
                        if (dist < 0.1875f) {
                            force.x = 0.0f;
                            force.y = *(f32 *)(obj + 0x200) * 10944.6865234375f /* 0x462B02BF */;
                            force.z = 0.0f;
                            force.w = 0.0f;
                        } else {
                            f32 mag = *(f32 *)(obj + 0x200) * 7296.4575f;
                            force.x = diff.x * mag;
                            force.y = diff.y * mag + *(f32 *)(obj + 0x200) * 5472.3433f;
                            force.z = diff.z * mag;
                            force.w = diff.w * mag;
                        }

                        if (force.y > 10944.6865234375f /* 0x462B02BF */) {
                            force.y = 10944.6865234375f /* 0x462B02BF */;
                        }

                        f32 carMass = *(f32 *)(*(s32 *)(subEnt + 0xC) + 0x164);
                        f32 scale = carMass / 1541.0f;
                        if (carMass < 1541.0f) {
                            f32 ratio = 1541.0f / carMass;
                            if (ratio > 2.0f) {
                                scale *= 2.0f;
                            } else {
                                scale *= ratio;
                            }
                        }

                        force.x *= scale;
                        force.y *= scale;
                        force.z *= scale;
                        force.w *= scale;

                        phys_body_add_force((void *)*(s32 *)(subEnt + 0xC), &force);

                        Vec4 impulse;
                        if (dist < 0.1875f) {
                            Vec4 *carVec = (Vec4 *)(*(s32 *)(subEnt + 0xC) + 0xA0);
                            f32 impMag = *(f32 *)(obj + 0x200) * 10944.6865234375f /* 0x462B02BF */ * 0.0625f;
                            impulse.x = carVec->x * impMag;
                            impulse.y = carVec->y * impMag;
                            impulse.z = carVec->z * impMag;
                            impulse.w = carVec->w * impMag;
                        } else {
                            impulse.x = force.z * 0.125f;
                            impulse.y = 0.0f;
                            impulse.z = -force.x * 0.125f;
                            impulse.w = 0.0f;
                        }

                        Vec4 *targetVel = (Vec4 *)(*(s32 *)(subEnt + 0xC) + 0x10);
                        targetVel->x += impulse.x;
                        targetVel->y += impulse.y;
                        targetVel->z += impulse.z;
                        targetVel->w += impulse.w;

                        if (*(f32 *)(obj + 0x200) > 0.25f) {
                            *(u32 *)(subEnt + 0x1C) |= 0x2400000;
                            if (!(*(u32 *)(ent + 0xD4) & 4)) {
                                *(s16 *)(ent + 0xC4) -= 1;
                            }
                        }
                    }
                }
            } else if (*(u8 *)(ent + 0xC6) == 2) {
                Vec4 diff;
                Vec4 *entPos = (Vec4 *)(ent + 0x40);
                diff.x = entPos->x - pos->x;
                diff.y = entPos->y - pos->y;
                diff.z = entPos->z - pos->z;
                diff.w = entPos->w - pos->w;

                f32 distSq = diff.x * diff.x + diff.y * diff.y + diff.z * diff.z;
                f32 dist = __builtin_sqrtf(distSq);

                if (dist > 1e-6f) {
                    f32 invDist = 1.0f / dist;
                    diff.x *= invDist;
                    diff.y *= invDist;
                    diff.z *= invDist;
                    diff.w *= invDist;
                }

                if (dist < *(f32 *)(ent + 0x74) + *(f32 *)(obj + 0x64) + radHalf) {
                    if (*(s32 *)(ent + 0xFC) >= 0) {
                        void (*callback)(s32, s32, s32, s32) = *(void (**)(s32, s32, s32, s32))(ent + 0xAC);
                        callback(8, ent, 0, 0); /* orig 0x001A9280: a2 = a3 = 0 (actor_prop_dispatch case 8 stores a2 at +0xF8) */
                    }
                    if (!(*(u32 *)(ent + 0xD4) & 4)) {
                        *(s16 *)(ent + 0xC4) -= 1;
                    }
                }
            }
        }
    }

    // Expand shockwave radius
    f32 newRadius = *(f32 *)(obj + 0x64) + *(f32 *)(obj + 0x68) * dt;
    *(f32 *)(obj + 0x64) = newRadius;

    if (newRadius > *(f32 *)(obj + 0x98)) {
        *(u32 *)(obj + 0x4) |= 0x80000000;
    } else {
        *(f32 *)(obj + 0x6C) += *(f32 *)(obj + 0x70) * dt;
        *(f32 *)(obj + 0x90) += *(f32 *)(obj + 0x94) * dt;

        radHalf = *(f32 *)(obj + 0x60) * 0.5f;
        f32 baseRad = *(f32 *)(obj + 0x64) - *(f32 *)(obj + 0x6C) * 0.5f;
        angleStep = 0.0f;

        for (i = 0; i < 40; i++) {
            s32 idx = (s32)(angleStep * 2607.5945f);
            f32 sinVal = D_00000954[idx & 0x3FFF];
            f32 cosVal = D_00000954[(idx + 0x1000) & 0x3FFF];

            f32 zBase = sinVal * baseRad;
            f32 xBase = cosVal * baseRad;
            f32 zStep = sinVal * radHalf;
            f32 xStep = cosVal * radHalf;

            if (!(*(u32 *)(obj + 0x4) & 2)) {
                for (j = 0; j < 3; j++) {
                    Vec4 v;
                    v.x = xBase;
                    v.y = (j == 1) ? *(f32 *)(obj + 0x6C) : 0.0f;
                    v.z = zBase;
                    v.w = 0.0f;

                    Vec4 *outVtx = (Vec4 *)(*(u8 **)(obj + 0x9C) + (j + i * 3) * 0x10);
                    outVtx->x = pos->x + v.x;
                    outVtx->y = pos->y + v.y;
                    outVtx->z = pos->z + v.z;
                    outVtx->w = pos->w + v.w;

                    xBase += xStep;
                    zBase += zStep;
                }
            } else {
                f32 queryPt[4]; /* x at +0, z at +8 (callee reads pos[0], pos[2]) */
                /* orig 001A9418..: xStep + (pos.x + xBase), zStep + (pos.z + zBase) */
                queryPt[0] = xStep + (pos->x + xBase);
                queryPt[2] = zStep + (pos->z + zBase);

                f32 groundY = track_query_ground((u16 **)(obj + i * 4 + 0x148), queryPt, 0);
                u8 *cell = obj + i * 4;

                /* With a poly hit the vertices use the returned height itself; the +0.125 lift (flag 8) only goes
                   into the per-segment cache. Without a hit the cached height is used. */
                if (*(s32 *)(cell + 0x148) != 0) {
                    *(f32 *)(cell + 0xA8) = groundY;
                    if (*(u32 *)(obj + 0x4) & 8) {
                        *(f32 *)(cell + 0xA8) = *(f32 *)(cell + 0xA8) + 0.125f;
                    }
                } else {
                    groundY = *(f32 *)(cell + 0xA8);
                }

                for (j = 0; j < 3; j++) {
                    Vec4 *outVtx = (Vec4 *)(*(u8 **)(obj + 0x9C) + (j + i * 3) * 0x10);
                    outVtx->x = pos->x + xBase;
                    outVtx->y = (j == 1) ? *(f32 *)(obj + 0x6C) + groundY : groundY;
                    outVtx->z = pos->z + zBase;
                    outVtx->w = 1.0f;

                    xBase += xStep;
                    zBase += zStep;
                }
            }

            angleStep += 0.15707964f; // 2*pi / 40
        }

        // Close vertex rings by copying the first 3 vertices (index 0..2) to the end (index 120..122)
        u8 *mesh = *(u8 **)(obj + 0x9C);
        for (j = 0; j < 3; j++) {
            *(Vec4 *)(mesh + 0x780) = *(Vec4 *)(mesh + 0x00);
            *(Vec4 *)(mesh + 0x790) = *(Vec4 *)(mesh + 0x10);
            *(Vec4 *)(mesh + 0x7A0) = *(Vec4 *)(mesh + 0x20);
        }

        *(u32 *)(obj + 0x4) |= 0x40000000;
    }
}
