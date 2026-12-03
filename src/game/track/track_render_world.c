/* @orig func_00161DC0 0x00161DC0 */
#include "ps2types.h"

/*
 * External function declarations
 */
extern void track_render_env_passes(void *arg0); /* func_00160E40 */
extern s32 frustum_test_sphere(f32 *pos, u8 *boxData, u32 axisIndex, f32 radius); /* func_0012D0C0 */
extern void track_draw_node_list(f32 arg0, void *arg1, void *arg2, u32 arg3, u32 arg4, u32 arg5); /* func_00161890 */

/*
 * External global variables (GP-relative)
 */
extern void *D_001F1EB0;    /* 0x7c0($gp) */
extern void *D_001F1EBC;    /* 0x7cc($gp) */
extern s32   D_001F1CE0[8]; /* 0x5f0($gp) */
extern f32   D_001F1CDC;    /* 0x5ec($gp) */
extern u32   D_001F1D04;    /* 0x614($gp) */
extern u32   D_001F1D08;    /* 0x618($gp) */
extern u32   D_001F1D10[];  /* 0x620($gp) */
extern u32   D_001F1D40[];  /* 0x650($gp) */
extern u8   *D_FFFF84B0;    /* -0x7b50($gp) */

/*
 * VU0 / Vector structures and helper functions
 */
typedef struct {
    f32 x, y, z, w;
} __attribute__((aligned(16))) Vector4;

typedef struct {
    Vector4 row[4];
} __attribute__((aligned(16))) Matrix4;

static inline void transform_point(Vector4 *out, const Matrix4 *m, const Vector4 *v) {
    ps2_vmul_mat4x4_v4((f32 *)out, (const f32 *)m, (const f32 *)v);
}

/*
 * func_00161DC0
 *
 * Processes scene objects/tracks against bounding limits and view transformations,
 * evaluating visibility, thresholds, and scheduling object/sound/render callbacks.
 */
void track_render_world(u8 *param1, u8 *param2) {
    s32 i;
    u8 count;
    u32 mask;
    u8 *v0_ptr;
    u8 *entry;
    u32 visited_mask;
    Vector4 trans_pos;
    /* s3 (visible flag), s4 (object), s5 (view) as in the original at every 00161890 call: it spills them and 0012DF70
     * copies those slots, as part of an uninitialised stack matrix, to the DMA buffer (tree 00166480). */
    register u32 rs3 __asm__("$19");
    register u8 *rs4 __asm__("$20");
    register u8 *rs5 __asm__("$21") = param2;
#define PIN345() __asm__ volatile("" : "+r"(rs3), "+r"(rs4), "+r"(rs5))
    volatile u8 frame_pad[48];   /* Match original 0xC0 stack frame: callee 00160E40 reads stale stack */

    frame_pad[0] = 0;
    if (D_001F1EB0 == NULL) {
        return;
    }

    v0_ptr = (u8 *)D_001F1EBC;
    entry = *(u8 **)(v0_ptr + 0x18);
    count = *(u8 *)(v0_ptr + 0x11);

    {
        u8 idx = *(u8 *)(*(u8 **)(param2 + 0x5BC) + 0xA);
        u8 *base = *(u8 **)(v0_ptr + 0x14);
        mask = *(u32 *)(base + idx * 0x40 + 0x3C);
    }

    track_render_env_passes(param2);

    for (i = 0; i < 8; i++) {
        D_001F1CE0[i] = -1;
    }

    visited_mask = 0;

    for (i = 0; i < (s32)count; i++, entry += 0x40) {
        u8 shift = *(u8 *)(entry + 0x34);
        if ((mask & (1U << shift)) != 0) {
            u8 **c_ptr = *(u8 ***)((u8 *)D_001F1EB0 + 0xC);
            u8 *obj = rs4 = *(u8 **)(*(u8 **)(c_ptr + 6) + i * 4);
            u8 *obj_sub = *(u8 **)(obj + 0x10);

            if ((*(u8 *)(obj_sub + 0x5F) & 0x40) == 0) {
                Vector4 *local_pos = (Vector4 *)(entry + 0x20);
                transform_point(&trans_pos, (const Matrix4 *)(param2 + 0x40), local_pos);

                if (*(u8 *)(entry + 0x35) != 0xFF) {
                    if ((visited_mask & (1U << shift)) == 0) {
                        f32 dist = *(f32 *)(entry + 0x38) * (trans_pos.z - *(f32 *)(entry + 0x30));
                        s32 cond_idx;

                        if (dist < *(f32 *)(param1 + 0x1188)) {
                            if (dist < *(f32 *)(param1 + 0x1184)) {
                                cond_idx = 0;
                            } else {
                                cond_idx = 1;
                            }
                        } else {
                            if (dist < *(f32 *)(param1 + 0x118C)) {
                                cond_idx = 2;
                            } else {
                                cond_idx = 3;
                            }
                        }

                        if ((*(u8 *)(entry + 0x35) & (1U << cond_idx)) == 0) {
                            continue;
                        }
                        visited_mask |= (1U << shift);
                    } else {
                        continue;
                    }
                }

                {
                    u32 res = frustum_test_sphere((f32 *)&trans_pos, param2, 0, *(f32 *)(entry + 0x30));
                    u32 s2 = 0;

                    rs3 = 0;

                    res &= 0xFF;
                    if (res == 2) {
                        rs3 = 1;
                        res = frustum_test_sphere((f32 *)&trans_pos, param2, 2, *(f32 *)(entry + 0x30)) & 0xFF;
                        if (res == 2) {
                            s2 = 1;
                        }
                    } else if (res == 3) {
                        rs3 = 1;
                        s2 = 1;
                    } else if (res == 0) {
                        rs3 = 1;
                        s2 = 0;
                    }

                    if (rs3 != 0) {
                        u32 *table;
                        u32 a3_val;
                        s32 offset_idx;

                        if (s2 != 0) {
                            a3_val = D_001F1D04;
                            table = D_001F1D10;
                            *(u32 *)(D_FFFF84B0 + 0x58C) = 0;
                        } else {
                            a3_val = D_001F1D08;
                            table = D_001F1D40;
                            *(u32 *)(D_FFFF84B0 + 0x58C) = 1;
                        }

                        *(u64 *)(D_FFFF84B0 + 0x600) |= 0x200;

                        if ((*(u8 *)(obj_sub + 0x5F) & 0x20) == 0) {
                            offset_idx = 0;
                        } else {
                            offset_idx = (s32)*(s8 *)(obj_sub + 0x24) + 1;
                        }

                        PIN345();
                track_draw_node_list(trans_pos.z + *(f32 *)(entry + 0x30),
                                      param2,
                                      obj,
                                      table[offset_idx],
                                      a3_val,
                                      1);
                        PIN345();
                    }
                }
            } else {
                s8 slot = *(s8 *)(obj_sub + 0x25);
                D_001F1CE0[slot] = i;
            }
        }
    }

    {
        s32 s1_val = (s32)(D_001F1CDC * 128.0f);

        for (i = 7; i >= 0; i--) {
            s32 idx = D_001F1CE0[i];
            if (idx != -1) {
                u8 **c_ptr = *(u8 ***)((u8 *)D_001F1EB0 + 0xC);
                u8 *obj = rs4 = *(u8 **)(*(u8 **)(c_ptr + 6) + idx * 4);
                u8 *obj_sub = *(u8 **)(obj + 0x10);
                u8 *ent_ptr = *(u8 **)((u8 *)D_001F1EBC + 0x18) + idx * 0x40;
                s32 offset_idx;
                u32 flags;
                f32 extra_z;

                transform_point(&trans_pos, (const Matrix4 *)(param2 + 0x40), (Vector4 *)(ent_ptr + 0x20));

                *(u32 *)(D_FFFF84B0 + 0x58C) = 0;
                *(u64 *)(D_FFFF84B0 + 0x600) |= 0x200;

                if ((*(u8 *)(obj_sub + 0x5F) & 0x20) != 0) {
                    offset_idx = (s32)*(s8 *)(obj_sub + 0x24) + 1;
                } else {
                    offset_idx = 0;
                }

                if (i < 2) {
                    flags = ((u32)s1_val << 16) | 6;
                } else {
                    flags = 2;
                }

                {
                    s32 mapped_idx = D_001F1CE0[i];
                    u8 *v_base = *(u8 **)((u8 *)D_001F1EBC + 0x18);
                    extra_z = *(f32 *)(v_base + mapped_idx * 0x40 + 0x30);
                }

                PIN345();
                track_draw_node_list(trans_pos.z + extra_z,
                              param2,
                              obj,
                              D_001F1D10[offset_idx],
                              D_001F1D04,
                              flags);
                PIN345();
            }
        }
    }
}
