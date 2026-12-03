/* @orig func_001B6C70 0x001B6C70 */
#include "ps2types.h"

/* Unknown callees */
extern void camera_set_model_matrix(void *a0, void *a1);
extern void render_flush_dirty_state(void);
extern void gs_ot_select_layer(s32 a0);
extern void gs_ot_set_mode(s32 a0, f32 f12);
extern void gs_ot_add_copy(u32 src, s32 qwc);
extern void gs_ot_add_ref(void *a0, s32 a1);

/* Global variables referenced by GP offsets */
#define gp_mgrHeader (*(void * volatile *)(ps2_gp + 0x33A0))
#define gp_cam3318   (*(void * volatile *)(ps2_gp + 0x3318))
#define gp_cam3314   (*(void * volatile *)(ps2_gp + 0x3314))
#define gp_cam3310   (*(void * volatile *)(ps2_gp + 0x3310))
#define gp_buf3320   ((void *)(ps2_gp + 0x3320))
#define gp_arr3330   ((struct { void *p0; s32 p1; } *)(ps2_gp + 0x3330))
#define gp_trig954   (*(const f32 * volatile *)(ps2_gp + 0x0954))
#define gp_obj7b50   (*(void * volatile *)(ps2_gp - 0x7B50))
#define gp_mat99c0   (*(void * volatile *)(ps2_gp - 0x6640))
#define gp_clip8030  ((const f32 *)(ps2_gp - 0x7FD0))

typedef struct ParticleItem {
    f32 pos[3];
    f32 pad0;
    u32 data10;
    u32 data14;
    f32 sizeX;
    f32 sizeY;
    f32 angle;
    u8 pass;
    u8 flags;
    u8 mode;
    u8 pad27;
    u8 pad28[8];
} ParticleItem;

typedef struct ParticleManager {
    ParticleItem items[100];
    /* at offset 0x1e00 */
} ParticleManager;

typedef struct CameraContext {
    u8 pad[0x7f0];
    void *activeObj;
} CameraContext;

typedef struct ViewContext {
    u8 pad0[0x1184];
    f32 distNear;
    f32 distFar;
    f32 distMax;
} ViewContext;

static inline void vu0_mul_mat4x4_v3(f32 *dst, const f32 *mat, const f32 *v) {
    f32 x = v[0], y = v[1], z = v[2];
    s32 i;
    for (i = 0; i < 4; i++) {
        dst[i] = ((mat[i] * x + mat[4 + i] * y) + mat[8 + i] * z) + mat[12 + i];
    }
}

/*
 * func_001B6C70: Particle rendering / transform processing loop.
 * Updates particle matrices and draws active particles based on pass and distance.
 */
void particle_sys_render(ViewContext *view) {
    s32 *mgrHeader = (s32 *)gp_mgrHeader;
    s32 count;
    s32 activeState;
    s32 pass;
    CameraContext *cam3318;
    u8 *obj;
    const f32 *clip_mat;
    volatile u32 *spr = (volatile u32 *)0x70000000;

    if (mgrHeader == NULL) {
        return;
    }

    count = *(s32 *)((u8 *)mgrHeader + 0x1e00);
    if (count <= 0) {
        return;
    }

    cam3318 = (CameraContext *)gp_cam3318;
    cam3318->activeObj = NULL;

    obj = (u8 *)gp_obj7b50;

    if (view != NULL) {
        void *viewTarget = *(void **)view;
        camera_set_model_matrix(viewTarget, (u8 *)viewTarget + 0x2c0);

        clip_mat = (const f32 *)((const u8 *)viewTarget + 0x180);

        if (viewTarget != NULL) {
            const u128 *src_m = (const u128 *)viewTarget;
            u128 *dst_m = (u128 *)obj;
            dst_m[0] = src_m[0];
            dst_m[1] = src_m[1];
            dst_m[2] = src_m[2];
            dst_m[3] = src_m[3];
        } else {
            *(f32 *)(obj + 0x00) = 1.0f;
            *(u32 *)(obj + 0x04) = 0;
            *(u32 *)(obj + 0x08) = 0;
            *(u32 *)(obj + 0x0c) = 0;
            *(u32 *)(obj + 0x10) = 0;
            *(f32 *)(obj + 0x14) = 1.0f;
            *(u32 *)(obj + 0x18) = 0;
            *(u32 *)(obj + 0x1c) = 0;
            *(u32 *)(obj + 0x20) = 0;
            *(u32 *)(obj + 0x24) = 0;
            *(f32 *)(obj + 0x28) = 1.0f;
            *(u32 *)(obj + 0x2c) = 0;
            *(u32 *)(obj + 0x30) = 0;
            *(u32 *)(obj + 0x34) = 0;
            *(u32 *)(obj + 0x38) = 0;
            *(f32 *)(obj + 0x3c) = 1.0f;
        }

        *(u64 *)(obj + 0x600) |= 1;
        if (*(u8 *)(obj + 0x40) != 1) {
            *(u8 *)(obj + 0x40) = 1;
            *(u64 *)(obj + 0x600) |= 1;
        }

        if ((u8 *)viewTarget + 0xc0 != NULL) {
            const u128 *src_m = (const u128 *)((const u8 *)viewTarget + 0xc0);
            u128 *dst_m = (u128 *)(obj + 0xa0);
            dst_m[0] = src_m[0];
            dst_m[1] = src_m[1];
            dst_m[2] = src_m[2];
            dst_m[3] = src_m[3];
        } else {
            *(f32 *)(obj + 0xa0) = 1.0f;
            *(u32 *)(obj + 0xa4) = 0;
            *(u32 *)(obj + 0xa8) = 0;
            *(u32 *)(obj + 0xac) = 0;
            *(u32 *)(obj + 0xb0) = 0;
            *(f32 *)(obj + 0xb4) = 1.0f;
            *(u32 *)(obj + 0xb8) = 0;
            *(u32 *)(obj + 0xbc) = 0;
            *(u32 *)(obj + 0xc0) = 0;
            *(u32 *)(obj + 0xc4) = 0;
            *(f32 *)(obj + 0xc8) = 1.0f;
            *(u32 *)(obj + 0xcc) = 0;
            *(u32 *)(obj + 0xd0) = 0;
            *(u32 *)(obj + 0xd4) = 0;
            *(u32 *)(obj + 0xd8) = 0;
            *(f32 *)(obj + 0xdc) = 1.0f;
        }

        *(u64 *)(obj + 0x600) |= 4;
        if (*(u8 *)(obj + 0xe0) != 1) {
            *(u8 *)(obj + 0xe0) = 1;
            *(u64 *)(obj + 0x600) |= 4;
        }
    } else {
        clip_mat = gp_clip8030;

        if (gp_mat99c0 == NULL) {
            *(f32 *)(obj + 0x00) = 1.0f;
            *(u32 *)(obj + 0x04) = 0;
            *(u32 *)(obj + 0x08) = 0;
            *(u32 *)(obj + 0x0c) = 0;
            *(u32 *)(obj + 0x10) = 0;
            *(f32 *)(obj + 0x14) = 1.0f;
            *(u32 *)(obj + 0x18) = 0;
            *(u32 *)(obj + 0x1c) = 0;
            *(u32 *)(obj + 0x20) = 0;
            *(u32 *)(obj + 0x24) = 0;
            *(f32 *)(obj + 0x28) = 1.0f;
            *(u32 *)(obj + 0x2c) = 0;
            *(u32 *)(obj + 0x30) = 0;
            *(u32 *)(obj + 0x34) = 0;
            *(u32 *)(obj + 0x38) = 0;
            *(f32 *)(obj + 0x3c) = 1.0f;
        } else {
            const u128 *src_m = (const u128 *)gp_mat99c0;
            u128 *dst_m = (u128 *)obj;
            dst_m[0] = src_m[0];
            dst_m[1] = src_m[1];
            dst_m[2] = src_m[2];
            dst_m[3] = src_m[3];
        }

        *(u64 *)(obj + 0x600) |= 1;
        if (*(u8 *)(obj + 0x40) != 1) {
            *(u8 *)(obj + 0x40) = 1;
            *(u64 *)(obj + 0x600) |= 1;
        }

        if ((u8 *)gp_mat99c0 + 0x40 == NULL) {
            *(f32 *)(obj + 0xa0) = 1.0f;
            *(u32 *)(obj + 0xa4) = 0;
            *(u32 *)(obj + 0xa8) = 0;
            *(u32 *)(obj + 0xac) = 0;
            *(u32 *)(obj + 0xb0) = 0;
            *(f32 *)(obj + 0xb4) = 1.0f;
            *(u32 *)(obj + 0xb8) = 0;
            *(u32 *)(obj + 0xbc) = 0;
            *(u32 *)(obj + 0xc0) = 0;
            *(u32 *)(obj + 0xc4) = 0;
            *(f32 *)(obj + 0xc8) = 1.0f;
            *(u32 *)(obj + 0xcc) = 0;
            *(u32 *)(obj + 0xd0) = 0;
            *(u32 *)(obj + 0xd4) = 0;
            *(u32 *)(obj + 0xd8) = 0;
            *(f32 *)(obj + 0xdc) = 1.0f;
        } else {
            const u128 *src_m = (const u128 *)((const u8 *)gp_mat99c0 + 0x40);
            u128 *dst_m = (u128 *)(obj + 0xa0);
            dst_m[0] = src_m[0];
            dst_m[1] = src_m[1];
            dst_m[2] = src_m[2];
            dst_m[3] = src_m[3];
        }

        *(u64 *)(obj + 0x600) |= 4;
        if (*(u8 *)(obj + 0xe0) != 1) {
            *(u8 *)(obj + 0xe0) = 1;
            *(u64 *)(obj + 0x600) |= 4;
        }
    }

    *(u64 *)(obj + 0x280) = 0x8000000048ULL;
    *(u64 *)(obj + 0x330) |= 0x40000;
    *(u64 *)(obj + 0x340) = 0x8000000048ULL;
    *(u64 *)(obj + 0x3f0) |= 0x40000;
    *(u8 *)(obj + 0x2a4) = (*(u8 *)(obj + 0x2a4) & ~1) | 1;
    *(u64 *)(obj + 0x330) |= 0x1000;
    *(u8 *)(obj + 0x364) = (*(u8 *)(obj + 0x364) & ~1) | 1;
    *(u64 *)(obj + 0x3f0) |= 0x1000;
    *(u64 *)(obj + 0x590) = 0x48;
    *(u8 *)(obj + 0x5a0) &= ~1;
    *(u64 *)(obj + 0x600) |= 0x20000;

    {
        u32 saved610 = *(u32 *)(obj + 0x610);
        void *saved7f0 = cam3318->activeObj;
        u32 saved574 = *(u32 *)(obj + 0x574);
        u32 saved608 = *(u32 *)(obj + 0x608);
        u32 saved60c = *(u32 *)(obj + 0x60c);

        *(u32 *)(obj + 0x610) = 0;
        *(void **)(obj + 0x574) = cam3318;
        *(void **)(obj + 0x608) = saved7f0;
        *(u32 *)(obj + 0x60c) = 0x7f;

        render_flush_dirty_state();

        cam3318->activeObj = *(void **)(obj + 0x608);
        *(u32 *)(obj + 0x610) = saved610;
        *(u32 *)(obj + 0x574) = saved574;
        *(u32 *)(obj + 0x608) = saved608;
        *(u32 *)(obj + 0x60c) = saved60c;
    }

    gs_ot_select_layer(1);
    gs_ot_set_mode(2, 0.0f);

    if (cam3318->activeObj != NULL) {
        gs_ot_add_copy((u32)cam3318, (u32)cam3318->activeObj);
    }
    gs_ot_add_ref(gp_buf3320, 1);

    spr[0x00 / 4] = 0x6c04c000;
    spr[0x10 / 4] = 0x3f800000;
    spr[0x1c / 4] = 0;
    spr[0x20 / 4] = 0;
    spr[0x2c / 4] = 0;
    spr[0x30 / 4] = 0;
    spr[0x3c / 4] = 0;
    spr[0x40 / 4] = 0;
    spr[0x44 / 4] = 0x6e02c004;

    activeState = -1;
    pass = 0;

    do {
        ParticleItem *item = (ParticleItem *)gp_mgrHeader;
        s32 i;
        s32 numItems = *(s32 *)((u8 *)item + 0x1e00);

        for (i = numItems; i > 0; i--, item++) {
            f32 tf[4] __attribute__((aligned(16)));

            if (item->pass != (u8)pass) {
                continue;
            }

            vu0_mul_mat4x4_v3(tf, clip_mat, item->pos);

            if (tf[2] <= 0.0f) {
                continue;
            }

            if (item->mode == 0) {
                if (activeState != -1) {
                    gs_ot_select_layer(1);
                    gs_ot_set_mode(2, 0.0f);
                    activeState = -1;
                }
            } else {
                gs_ot_select_layer(1);
                gs_ot_set_mode(0, tf[2]);

                if (pass != 0) {
                    CameraContext *cam3314 = (CameraContext *)gp_cam3314;
                    if (cam3314->activeObj != NULL) {
                        gs_ot_add_ref(cam3314, (s32)cam3314->activeObj);
                    }
                }

                if (cam3318->activeObj != NULL) {
                    gs_ot_add_copy((u32)cam3318, (u32)cam3318->activeObj);
                }
                gs_ot_add_ref(gp_buf3320, 1);
                activeState = 0;
            }

            {
                f32 sinVal = 0.0f;
                f32 cosVal = 1.0f;

                if (item->angle != 0.0f) {
                    const f32 *trig = gp_trig954;
                    u32 idx = (u32)(item->angle * 2607.5945f);
                    sinVal = trig[idx & 0x3fff];
                    cosVal = trig[(idx + 0x1000) & 0x3fff];
                }

                *(f32 *)((u8 *)spr + 0x04) = tf[0];
                *(f32 *)((u8 *)spr + 0x08) = tf[1];
                *(f32 *)((u8 *)spr + 0x0c) = tf[2];
                *(f32 *)((u8 *)spr + 0x14) = cosVal;
                *(f32 *)((u8 *)spr + 0x18) = sinVal;
                *(f32 *)((u8 *)spr + 0x24) = -sinVal;
                *(f32 *)((u8 *)spr + 0x28) = cosVal;
                *(f32 *)((u8 *)spr + 0x34) = item->sizeX;
                *(f32 *)((u8 *)spr + 0x38) = item->sizeY;
                spr[0x48 / 4] = item->data10;
                spr[0x4c / 4] = item->data14;
            }

            if ((item->flags & 0x80) == 0) {
                *(f32 *)((u8 *)spr + 0x34) = item->sizeX;
                *(f32 *)((u8 *)spr + 0x38) = item->sizeY;
                spr[0x48 / 4] = item->data10;
                spr[0x4c / 4] = item->data14;
                gs_ot_add_copy(0x70000000U, 5);
                gs_ot_add_ref(gp_arr3330[item->flags].p0, gp_arr3330[item->flags].p1);
            } else {
                s32 distIdx = 0;

                if (pass == 0) {
                    if (tf[2] < view->distFar) {
                        distIdx = 1;
                        if (tf[2] < view->distNear) {
                            distIdx = 0;
                        }
                    } else {
                        distIdx = 3;
                        if (tf[2] < view->distMax) {
                            distIdx = 2;
                        }
                    }
                }

                spr[0x48 / 4] = item->data10;
                spr[0x4c / 4] = item->data14;

                if ((item->flags & 3) != 0) {
                    *(f32 *)((u8 *)spr + 0x34) = 0.0f;
                    *(f32 *)((u8 *)spr + 0x38) = item->sizeX * (f32)(item->flags & 3) * 0.5f;
                    gs_ot_add_copy(0x70000000U, 5);
                    gs_ot_add_ref(gp_arr3330[3 - distIdx].p0, gp_arr3330[3 - distIdx].p1);
                }

                {
                    u32 midBits = ((u32)item->flags >> 2) & 7;
                    if (midBits != 0) {
                        *(f32 *)((u8 *)spr + 0x34) = item->sizeX;
                        *(f32 *)((u8 *)spr + 0x38) = item->sizeX * 1.5f;
                        gs_ot_add_copy(0x70000000U, 5);
                        gs_ot_add_ref(gp_arr3330[midBits + 3].p0, gp_arr3330[midBits + 3].p1);
                    }
                }

                {
                    u32 hiBits = ((u32)item->flags >> 5) & 3;
                    if (hiBits != 0) {
                        f32 baseVal = item->sizeX * (f32)hiBits * 0.4f;
                        *(f32 *)((u8 *)spr + 0x34) = baseVal;
                        *(f32 *)((u8 *)spr + 0x38) = baseVal + 0.015625f;
                        gs_ot_add_copy(0x70000000U, 5);
                        gs_ot_add_ref(gp_arr3330[3 - distIdx].p0, gp_arr3330[3 - distIdx].p1);

                        *(f32 *)((u8 *)spr + 0x38) = baseVal - 0.015625f;
                        gs_ot_add_copy(0x70000000U, 5);
                        gs_ot_add_ref(gp_arr3330[3 - distIdx].p0, gp_arr3330[3 - distIdx].p1);
                    }
                }
            }

            if (item->mode != 0) {
                CameraContext *cam3310 = (CameraContext *)gp_cam3310;
                if (cam3310->activeObj != NULL) {
                    gs_ot_add_ref(cam3310, (s32)cam3310->activeObj);
                }
            }
        }

        if (pass == 0) {
            pass = 1;
            gs_ot_select_layer(1);
            gs_ot_set_mode(2, 0.0f);

            {
                CameraContext *cam3314 = (CameraContext *)gp_cam3314;
                if (cam3314->activeObj != NULL) {
                    gs_ot_add_ref(cam3314, (s32)cam3314->activeObj);
                }
            }
        } else {
            break;
        }
    } while (1);

    gs_ot_select_layer(1);
    gs_ot_set_mode(2, 0.0f);

    {
        CameraContext *cam3310 = (CameraContext *)gp_cam3310;
        if (cam3310->activeObj != NULL) {
            gs_ot_add_ref(cam3310, (s32)cam3310->activeObj);
        }
    }
}
