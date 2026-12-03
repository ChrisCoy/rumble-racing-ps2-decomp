/* @orig func_001828A0 0x001828A0 */
#include "ps2types.h"

/*
 * func_001828A0
 * Initializes and updates car/vehicle dynamics/audio properties,
 * checking parameters against thresholds, playing sound triggers via func_00156B00,
 * evaluating conditions with func_00162670 and func_00182660,
 * and performing VU0/coprocessor vector transformation on matrices.
 */

/* External function declarations */
extern void actor_base_dispatch(s32 mode, void *obj, void *params, ...); /* func_0016D0A0 */
extern f32 track_query_ground(void *pLastPoly, void *pos, void *outNormal); /* func_00162670 */
extern void cam_target_rig_attach(u32 sound_id, void *obj, f32 volume); /* func_00156B00 */
extern s32 actor_projectile_setup_phys(f32 ratio, void *obj); /* func_00182660 */

/* External global variables (GP-relative in original binary) */
extern void *D_00000AD0;
extern s32 D_00000BC8;
extern s32 D_00001060[][16];
extern s32 D_000010E0[];

struct Obj80 {
    u8 pad0[0x34];
    f32 unk34;
    u8 pad38[0xc];
    f32 unk44;
    u8 pad48[0xc];
    u128 mtx_col;
};

struct ObjParam {
    u8 pad0[8];
    struct ObjParamInner *inner;
};

struct ObjParamInner {
    u8 pad0[0x28];
    struct ObjF4 *unk28;
    u8 unk2c;
    u8 pad2d[3];
    s32 unk30;
};

struct ObjF4 {
    u8 pad0[0xc6];
    u8 unkc6;
    u8 padc7[0x91];
    u8 *p_index;
};

struct VehicleObj {
    u8 pad0[0x10];
    u128 mtx[4];          /* 0x10, 0x20, 0x30, 0x40 */
    u128 pos_res;         /* 0x50 */
    u8 pad60[0x10];
    f32 unk70;            /* 0x70 */
    u8 pad74[0xc];
    struct Obj80 *obj80;  /* 0x80 */
    u8 pad84[0x30];
    u8 unkb4[0x20];       /* 0xb4 */
    u8 padD4[0];
    u32 flags_d4;         /* 0xd4 */
    u8 padD8[0x14];
    u8 unkec;             /* 0xec */
    u8 unked;             /* 0xed */
    u8 padEE[2];
    s32 unkf0;            /* 0xf0 */
    struct ObjF4 *unkf4;  /* 0xf4 */
    s32 unkf8;            /* 0xf8 */
    f32 unkfc;            /* 0xfc */
    u32 unk100;           /* 0x100 */
    u32 unk104;           /* 0x104 */
    u32 unk108;           /* 0x108 */
};

u32 actor_projectile_init(struct VehicleObj *self, struct ObjParam *param, u32 arg2) {
    struct ObjParamInner *inner;
    struct ObjF4 *f4;
    s32 val30;

    actor_base_dispatch(2, self, param, arg2);

    inner = param->inner;
    self->flags_d4 |= 0x02000000;
    self->unkec = inner->unk2c;
    self->unk100 = 0x3a240b35;
    self->unkf0 = 0x960;
    self->unkf4 = inner->unk28;

    if (*(s32 *)((u8 *)D_00000AD0 + 0x2c) == 0) {
        self->unkf8 = D_00000BC8;
    } else {
        f4 = self->unkf4;
        if (f4 != NULL && f4->unkc6 == 1) {
            u8 idx = *f4->p_index;
            s32 i;
            for (i = 0; i < D_000010E0[idx]; i++) {
                if (D_00000BC8 == D_00001060[idx][i]) {
                    cam_target_rig_attach( (u32)idx, self, 2.0f);
                }
            }
        }
    }

    self->unk104 = 0;
    self->unk108 = 0;
    self->unk70 = track_query_ground(&self->unkb4, &self->mtx[3], NULL);

    self->unked = (inner->unk30 >= 601);
    if (self->unked) {
        val30 = inner->unk30;
        if (val30 < 600) {
            val30 = 600;
        } else if (val30 >= 3601) {
            val30 = 3600;
        }

        if (self->unkec == 0 || self->unkec == 7 || self->unkec == 8) {
            f32 ratio = ((f32)val30 - 600.0f) / 3000.0f;
            if (actor_projectile_setup_phys(ratio, self) == 0) {
                self->unked = 0;
            } else {
                return 0;
            }
        } else {
            return 0;
        }
    }

    self->unkfc = (self->unk70 + self->obj80->unk44) - self->obj80->unk34;
    ((f32 *)&self->mtx[3])[1] += 0.3125f; /* +0x44: y of the position row */

    /*
     * VU0 micro-operations:
     * lqc2 vf1, 0x10(self)
     * lqc2 vf2, 0x20(self)
     * lqc2 vf3, 0x30(self)
     * lqc2 vf4, 0x40(self)
     * lqc2 vf9, 0x50(self->obj80)
     * vmulax.xyzw  ACC, vf1, vf9
     * vmadday.xyzw ACC, vf2, vf9
     * vmaddaz.xyzw ACC, vf3, vf9
     * vmaddw.xyzw  vf10, vf4, vf9
     * sqc2 vf10, 0x50(self)
     */
    ps2_vmul_mat4x4_v4((f32 *)((u8 *)self + 0x50), (const f32 *)((const u8 *)self + 0x10), (const f32 *)((const u8 *)self->obj80 + 0x50));
    return 0;
}
