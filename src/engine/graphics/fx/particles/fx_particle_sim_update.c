/* @orig func_00131E30 0x00131E30 */
#include "ps2types.h"

/* Forward declarations of callees */
/* Original passes three floats in $f12-$f14 and the matrix pointer in $a0.
 * NOTE: callee is a naked stub declared (void); it needs this signature on its
 * definition so C callers pass the right registers. */
extern void math_euler_to_matrix(f32 x, f32 y, f32 z, void *out);
extern void fx_emitter_spawn_particles(void *, s32, u32, u32, u32);
extern void fx_particle_step_vec4_clamp(f32, void *, void *, void *);
extern void fx_particle_step_pos_clamp(void *, void *, void *, f32);
extern f32 track_query_ground(void *, void *, void *);

/* External globals */
extern u8 D_001E0420[];
extern u32 D_0000DC94; /* -0x236c($gp) */
extern f32 *D_00000954; /* lw 0x954($gp): POINTER to the 16K-entry sine table */

/* Helper vector structure for 128-bit aligned quadwords (R5900 VU / vector registers) */
typedef struct __attribute__((aligned(16))) {
    f32 x, y, z, w;
} Vec4f;

static inline f32 ps2_sqrt(f32 val) {
    return sqrtf(val);
}

static inline void vu0_bounce(f32 *vel, const f32 *norm, const f32 *elasticity_ptr) {
    f32 dot = (vel[0] * norm[0] + vel[1] * norm[1]) + vel[2] * norm[2];
    f32 k = 1.0f - *elasticity_ptr;
    s32 i;
    for (i = 0; i < 4; i++) {
        f32 vn = norm[i] * dot;
        f32 vt = vel[i] - vn;
        vel[i] = (vn * -0.5f) + vt * k;
    }
}

static inline void vu0_madd4_inplace(f32 *dst, const f32 *src, f32 s) {
    s32 i;
    for (i = 0; i < 4; i++) dst[i] = dst[i] + src[i] * s;
}

static inline void vu0_madd3_inplace(f32 *dst, const f32 *src, f32 s) {
    dst[0] = dst[0] + src[0] * s;
    dst[1] = dst[1] + src[1] * s;
    dst[2] = dst[2] + src[2] * s;
}

/**
 * func_00131E30: Particle / physics simulation update tick.
 * Updates ring buffer of particle nodes, tests collisions against terrain/surfaces,
 * applies velocity, gravity/acceleration forces, and triggers particle lifecycle callbacks.
 */
void fx_particle_sim_update(f32 dt, void *obj) {
    u8 *self = (u8 *)obj;
    s32 mode = *(s32 *)(self + 0x4);
    s32 stride;
    u32 flags;
    s32 has_collided = 0;
    s32 cached_type = -2;

    if (mode == 3) {
        stride = 0xc0;
    } else if (mode == 2) {
        stride = 0x110;
    } else {   /* mode 0 too: beqz $a0 with 0x80 in the delay slot (0x131E94) */
        stride = 0x80;
    }

    flags = *(u32 *)(self + 0xc);
    if ((flags & 0x10000000) == 0) {
        *(u32 *)(self + 0xc) = flags | 0x8000;
    } else {
        *(u32 *)(self + 0xc) = flags & 0xffff7fff;
    }

    *(u32 *)(self + 0xc) &= 0xefffffff;
    flags = *(u32 *)(self + 0xc);

    /* Copy position vector from target/emitter */
    if ((flags & 0x00c00000) != 0 || (flags & 0x00020000) != 0) {
        u8 *src = *(u8 **)(self + 0x160);
        if (src != NULL) {
            *(Vec4f *)(self + 0xe0) = *(Vec4f *)(src + 0x30);
        } else {
            *(Vec4f *)(self + 0xe0) = *(Vec4f *)(self + 0x150);
        }
    } else {
        u8 *src = *(u8 **)(self + 0x160);
        if (src == NULL) {
            *(Vec4f *)(self + 0xe0) = *(Vec4f *)(self + 0x150);
        } else {
            *(Vec4f *)(self + 0xe0) = *(Vec4f *)(src + 0x30);
        }
    }

    Vec4f lead_pos;
    u8 *src = *(u8 **)(self + 0x160);
    if (src == NULL) {
        lead_pos = *(Vec4f *)(self + 0x150);
    } else {
        lead_pos = *(Vec4f *)(src + 0x30);
    }

    flags = *(u32 *)(self + 0xc);
    if ((flags & 0x800) == 0) {
        u8 *sub = *(u8 **)(self + 0x16c);
        if (sub == NULL) {
            *(f32 *)(self + 0xf0) = track_query_ground(self + 0x110, &lead_pos, self + 0x100);
            *(u32 *)(self + 0x10c) = 0;
        } else {
            *(u32 *)(self + 0x110) = *(u32 *)sub;
        }
    }

    flags = *(u32 *)(self + 0xc);
    if ((flags & 0x01008000) != 0 && (flags & 0x1000) != 0) {
        return;
    }

    s32 count = *(s32 *)(self + 0x178);
    if (count > 0) {
        f32 rot_speed = *(f32 *)(self + 0xc4);
        if (rot_speed != 0.0f) {
            f32 angle = *(f32 *)(self + 0xb8) + rot_speed * dt;
            *(f32 *)(self + 0xb8) = angle;
            math_euler_to_matrix(angle, *(f32 *)(self + 0xbc), *(f32 *)(self + 0xc0), self + 0x120);
        }

        s32 head_idx = *(s32 *)(self + 0x170);
        f32 max_age = 0.0f;
        f32 min_dist_sq = 0.00390625f;
        s32 collision_counter = 0;
        u8 *type_def = NULL;
        u32 type_flags = 0;
        f32 type_f20 = 0.0f;
        u32 has_type_flag = 0;
        Vec4f vel_offset, acc_offset, dir_offset;

        for (s32 i = 0; i < count; i++) {
            u8 *node = *(u8 **)(self + 0x184) + head_idx * stride;
            f32 cur_dist_sq = min_dist_sq;

            if ((*(u32 *)(node + 0x34) & 0x04000000) == 0) {
                if ((head_idx & 7) == 0 || i == count - 1) {
                    if ((*(u32 *)(self + 0xc) & 0x00020000) != 0) {
                        f32 px = *(f32 *)(node + 0x0);
                        f32 py = *(f32 *)(node + 0x4);
                        f32 pz = *(f32 *)(node + 0x8);
                        cur_dist_sq = px * px + py * py + pz * pz;
                    } else {
                        Vec4f diff;
                        diff.x = *(f32 *)(self + 0xe0) - *(f32 *)(node + 0x0);
                        diff.y = *(f32 *)(self + 0xe4) - *(f32 *)(node + 0x4);
                        diff.z = *(f32 *)(self + 0xe8) - *(f32 *)(node + 0x8);
                        cur_dist_sq = diff.x * diff.x + diff.y * diff.y + diff.z * diff.z;
                    }

                    f32 age = *(f32 *)(node + 0x50);
                    if (age > max_age) {
                        max_age = age;
                    }
                    if (cur_dist_sq < min_dist_sq) {
                        cur_dist_sq = min_dist_sq;
                    }
                }

                s32 node_type = *(s32 *)(node + 0x30);
                if (cached_type != node_type) {
                    if (node_type < 0) {
                        type_def = self + 0x10;
                    } else {
                        type_def = D_001E0420 + node_type * 0x80;
                    }
                    type_flags = *(u32 *)(type_def + 0x4);
                    type_f20 = *(f32 *)(type_def + 0xc);
                    has_type_flag = (type_flags & 0x40000000) != 0;

                    vel_offset = *(Vec4f *)(type_def + 0x70);
                    acc_offset = *(Vec4f *)(type_def + 0x40);
                    dir_offset = *(Vec4f *)(type_def + 0x60);
                    cached_type = node_type;
                }

                f32 timer = *(f32 *)(node + 0x38);
                if (timer > 0.0f) {
                    timer -= dt;
                    *(f32 *)(node + 0x38) = timer;
                    if (timer <= 0.0f) {
                        *(u32 *)(node + 0x34) |= 0x04000000;
                    }
                }

                if ((*(u32 *)(node + 0x34) & 0x78000000) == 0x78000000) {
                    if ((type_flags & 0x20000000) == 0) {
                        *(u32 *)(node + 0x34) |= 0x04000000;
                    }
                } else {
                    if ((type_flags & 0x400) != 0) {
                        fx_particle_step_pos_clamp( node, &vel_offset, &acc_offset, dt);
                    } else {
                        fx_particle_step_vec4_clamp(dt, node, &vel_offset, &acc_offset);
                    }
                }

                u32 node_flags = *(u32 *)(node + 0x34);
                if ((node_flags & 0x00400000) == 0) {
                    if ((type_flags & 0x2a) != 0) {
                        if ((node_flags & 0x00200000) != 0) {
                            *(u32 *)(node + 0x34) |= 0x04000000;
                            goto next_node;
                        }

                        if (((collision_counter + D_0000DC94) & 7) == 0 || !has_collided) {
                            Vec4f test_pos = *(Vec4f *)(node + 0x0);
                            Vec4f ground_norm;
                            f32 ground_h = track_query_ground(node + 0x54, &test_pos, &ground_norm);
                            ground_norm.w = 0.0f;
                            has_collided = 1;

                            if (*(s32 *)(node + 0x54) == 0) {
                                *(u32 *)(node + 0x34) |= 0x04000000;
                                goto next_node;
                            }

                            if (*(f32 *)(node + 0x4) < ground_h && *(f32 *)(node + 0x44) < 0.0f) {
                                if ((type_flags & 0x2) != 0) {
                                    *(u32 *)(node + 0x34) |= 0x04000000;
                                } else if ((type_flags & 0x20) == 0) {
                                    if ((type_flags & 0x8) != 0) {
                                        f32 vx = *(f32 *)(node + 0x40);
                                        f32 vy = *(f32 *)(node + 0x44);
                                        f32 vz = *(f32 *)(node + 0x48);
                                        f32 speed = ps2_sqrt(vx * vx + vy * vy + vz * vz);
                                        if (speed < 0.3125f) {
                                            *(f32 *)(node + 0x4) = ground_h;
                                            *(Vec4f *)(node + 0x40) = (Vec4f){0.0f, 0.0f, 0.0f, 0.0f};
                                            *(u32 *)(node + 0x64) = 0;
                                            *(u32 *)(node + 0x34) |= 0x00400000;
                                        } else {
                                            *(f32 *)(node + 0x4) = ground_h;
                                            vu0_bounce((f32 *)(node + 0x40), (const f32 *)&ground_norm, (const f32 *)(type_def + 0x28));
                                        }
                                    }
                                } else {
                                    *(f32 *)(node + 0x4) = ground_h;
                                    *(Vec4f *)(node + 0x40) = (Vec4f){0.0f, 0.0f, 0.0f, 0.0f};
                                    *(u32 *)(node + 0x64) = 0;
                                    *(u32 *)(node + 0x34) |= 0x00400000;
                                }
                            }
                        }
                        collision_counter++;
                        *(u32 *)(node + 0x34) &= ~0x00200000;
                    }

                    if (has_type_flag || type_f20 != 0.0f) {
                        Vec4f drag_acc;
                        if (type_f20 == 0.0f) {
                            drag_acc = (Vec4f){0.0f, 0.0f, 0.0f, 0.0f};
                        } else {
                            f32 neg_drag = -type_f20;
                            drag_acc.x = *(f32 *)(node + 0x40) * neg_drag;
                            drag_acc.y = *(f32 *)(node + 0x44) * neg_drag;
                            drag_acc.z = *(f32 *)(node + 0x48) * neg_drag;
                            drag_acc.w = *(f32 *)(node + 0x4c) * neg_drag;
                        }

                        if (has_type_flag) {
                            drag_acc.x += dir_offset.x;
                            drag_acc.y += dir_offset.y;
                            drag_acc.z += dir_offset.z;
                            drag_acc.w += dir_offset.w;
                        }

                        vu0_madd4_inplace((f32 *)(node + 0x40), (const f32 *)&drag_acc, dt);
                    }

                    f32 new_age = *(f32 *)(node + 0x50) + *(f32 *)(type_def + 0x18) * dt;
                    *(f32 *)(node + 0x50) = new_age;
                    *(f32 *)(node + 0x1c) = new_age * 0.5f;

                    vu0_madd3_inplace((f32 *)(node + 0x0), (const f32 *)(node + 0x40), dt);

                    s32 obj_mode = *(s32 *)(self + 0x4);
                    if (obj_mode == 3) {
                        *(f32 *)(node + 0x60) += *(f32 *)(node + 0x6c) * dt;
                        *(f32 *)(node + 0x64) += *(f32 *)(node + 0x70) * dt;
                        *(f32 *)(node + 0x68) += *(f32 *)(node + 0x74) * dt;
                    } else if (obj_mode == 2) {
                        *(f32 *)(node + 0x60) += *(f32 *)(node + 0x6c) * dt;
                        *(f32 *)(node + 0x64) += *(f32 *)(node + 0x70) * dt;
                        *(f32 *)(node + 0x68) += *(f32 *)(node + 0x74) * dt;
                        math_euler_to_matrix(*(f32 *)(node + 0x60), *(f32 *)(node + 0x64), *(f32 *)(node + 0x68), node + 0x80);

                        if (*(s32 *)(self + 0x8) == 1) {
                            *(f32 *)(node + 0xc4) -= *(f32 *)(node + 0x6c) * 0.1f;
                            *(f32 *)(node + 0xc8) -= *(f32 *)(node + 0x70) * 0.1f;
                            *(f32 *)(node + 0xcc) -= *(f32 *)(node + 0x74) * 0.1f;
                            *(u32 *)(node + 0xc0) |= 1;
                        }

                        if ((*(u32 *)(node + 0xc0) & 1) != 0) {
                            *(f32 *)(node + 0x6c) += *(f32 *)(node + 0xc4) * dt;
                            *(f32 *)(node + 0x70) += *(f32 *)(node + 0xc8) * dt;
                            *(f32 *)(node + 0x74) += *(f32 *)(node + 0xcc) * dt;
                            *(u32 *)(node + 0xc4) = 0;
                            *(u32 *)(node + 0xc8) = 0;
                            *(u32 *)(node + 0xcc) = 0;
                            *(u32 *)(node + 0xc0) &= ~1;
                        }
                    } else if (*(f32 *)(node + 0x64) != 0.0f) {
                        f32 rot_val = *(f32 *)(node + 0x60) + *(f32 *)(node + 0x64) * dt;
                        *(f32 *)(node + 0x60) = rot_val;
                        s32 lut_idx = (s32)(2607.5945f * rot_val);   /* cvt.w.s: signed */
                        *(u32 *)(node + 0x10) = *(u32 *)((u8 *)D_00000954 + ((lut_idx & 0x3fff) << 2));
                        *(u32 *)(node + 0x14) = *(u32 *)((u8 *)D_00000954 + (((lut_idx + 0x1000) & 0x3fff) << 2));
                    }
                } else if ((type_flags & 0x2a) != 0) {
                    collision_counter = 0;
                    has_collided = 0;
                    *(u32 *)(node + 0x34) &= ~0x00200000;
                }
            }

next_node:
            head_idx++;
            min_dist_sq = cur_dist_sq;
            if (head_idx >= *(s32 *)(self + 0x174)) {
                head_idx = 0;
            }
        }

        f32 total_extent = max_age + ps2_sqrt(min_dist_sq);
        *(f32 *)(self + 0xd4) = total_extent;
        if (total_extent > *(f32 *)(self + 0xd8)) {
            *(f32 *)(self + 0xd8) = total_extent;
        }
    }

    /* Spawn / trigger timer check */
    s32 spawn_id = *(s32 *)(self + 0x98);
    if (spawn_id != -2) {
        f32 spawn_timer = *(f32 *)(self + 0x94);
        if (spawn_timer > 0.0f) {
            spawn_timer -= dt;
            *(f32 *)(self + 0x94) = spawn_timer;
            if (spawn_timer <= 0.0f) {
                *(u32 *)(self + 0x94) = *(u32 *)(self + 0x90);
                fx_emitter_spawn_particles(obj, spawn_id, 0, 0, *(u32 *)(self + 0x9c));
            }
        }
    }

    /* Ring buffer compaction / retire inactive nodes from front */
    if (*(s32 *)(self + 0x178) <= 0) {
        if ((*(u32 *)(self + 0xc) & 0x40200000) == 0x40200000) {
            *(u32 *)(self + 0xc) |= 0x20000000;
        }
    } else {
        while (*(s32 *)(self + 0x178) > 0) {
            s32 cur_head = *(s32 *)(self + 0x170);
            u8 *node = *(u8 **)(self + 0x184) + cur_head * stride;
            if ((*(u32 *)(node + 0x34) & 0x04000000) == 0) {
                break;
            }
            *(s32 *)(self + 0x178) -= 1;
            cur_head++;
            if (cur_head >= *(s32 *)(self + 0x174)) {
                cur_head = 0;
            }
            *(s32 *)(self + 0x170) = cur_head;
        }
    }
}
