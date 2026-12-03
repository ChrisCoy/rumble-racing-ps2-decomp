/* @orig func_00147150 0x00147150 */
#include "ps2types.h"

/*
 * func_00147150
 * Spawns/configures an entity/effect using a node query and transform setups.
 */

struct Node {
    void *ptr;
};

struct UnknownSub {
    u8 pad0[8];
    void *func1;                 /* +0x08 */
    struct UnknownSub2 *sub2;    /* +0x0C (lw 0xc: gets 0x15c) */
    u8 pad10[4];
    struct UnknownSub3 *sub3;    /* +0x14 (lw 0x14: gets the callback at +8) */
    u8 pad18[0x18];
    u32 unk30;
    u8 pad34[4];
    u32 flags38;
    void *unk3c;
    u8 pad40[8];
    void *unk48;
};

struct UnknownSub3 {
    u8 pad0[8];
    void *func;
};

struct UnknownSub2 {
    u8 pad0[0x15c];
    f32 unk15c;
};

struct EntityTarget {
    u8 pad0[0xc6];
    u8 type_c6;
    u8 padC7[0x91];
    u8 *pByte;
};

struct TargetContainer {
    u8 pad0[0xa08];
    struct EntityTarget *target;
};

struct EntityObj {
    u8 pad0[0x10];
    u8 sub10[0x98];
    struct UnknownSub *subA8;
    u8 padAC[0x44];
    u32 flagsF0;
    u8 padF4[0x18];
    void *unk10C;
    void *unk110;
};

struct SparkConfig {
    f32 vf0[4];                  /* +0x00: sqc2 $vf0 = (0,0,0,1) */
    f32 f10;
    f32 f14;
    f32 f18;
    f32 f1C;
    u32 zero20;
    u32 zero24;
    u32 zero28;
    u32 zero2C;
    u32 zero30;
    u32 zero34;
    u32 zero38;
    f32 f3C;
    u32 zero40;
    u32 zero44;
    f32 f48;
    u32 zero4C;
    u32 zero50;
    u32 zero54;
    u32 zero58;
    u32 zero5C;
    u32 zero60;
    u32 val64;
    void *targetPtr;
};

extern struct Node *res_find(s32 key1, s32 key2); /* func_00127C90 */
extern s32 car_powerup_find_target(f32 unused_f12, f32 dt, f32 arg2_f, void *car, f32 *out_vel, f32 *out_pos, f32 *out_pred); /* func_00146C30 */
extern f32 track_query_ground(u16 **pLastPoly, f32 *pos, f32 *outNormal); /* func_00162670 */
extern void *phys_prop_spawn(void *a0, void *a1, void *a2, void *a3, s32 a4, void *a5, s32 a6); /* func_0014AFE0 */
extern void *fx_spawn_timed_burst(u32 param_1); /* func_00135DD0 */
extern void *fx_spark_spawn(struct SparkConfig *cfg); /* func_00173B40 */
extern void cam_target_rig_attach(s32 index, s32 param2, f32 param3);   /* param2 = the object */

extern void func_001470F0(void);
extern void func_00147140(void);

extern void *D_001F0F60;
extern void *D_001F22B8;
extern struct { u8 pad[0x2c]; s32 val; } *D_001F21C0;
extern void *D_001F2750[16][16];
extern s32 D_001F27D0[];

/* The original keeps s2 = container, s1 = mode, s0 = child/obj, $f20 = arg0 and never touches s3..s8 / $f21+.
   Callees spill those registers into stack slots that deeper original code reads back as stale data
   (010AB1D0 <- 0012036C copy), so the C keeps the same values in the same registers at every call. */
register u32 __res_s3 __asm__("$19");
register u32 __res_s4 __asm__("$20");
register u32 __res_s5 __asm__("$21");
register u32 __res_s6 __asm__("$22");
register u32 __res_s7 __asm__("$23");
register u32 __res_s8 __asm__("$30");
register f32 __res_f21 __asm__("$f21");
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

/* EABI: f12 = arg0, a0 = container, a1 = mode, a2 = key2 */
void car_powerup_trigger_fx(f32 arg0, struct TargetContainer *container, s32 mode, s32 key2) {
    s32 status;
    struct Node *node;
    struct EntityObj *child;
    struct EntityObj *obj;
    u8 sp50[16] __attribute__((aligned(16)));
    u8 sp60[16] __attribute__((aligned(16)));
    u8 sp70[16] __attribute__((aligned(16)));
    struct SparkConfig cfg __attribute__((aligned(16)));
    register u32 rs1 __asm__("$17") = (u32)mode;
    register u32 rs2 __asm__("$18") = (u32)container;
    register f32 rf20 __asm__("$f20") = arg0;
    register u32 rs0 __asm__("$16");
#define PIN12() __asm__ volatile("" :: "r"(rs1), "r"(rs2), "f"(rf20))
#define PIN012() __asm__ volatile("" :: "r"(rs0), "r"(rs1), "r"(rs2), "f"(rf20))

    status = 0;
    PIN12();
    node = res_find(0x6f336420, key2);
    child = (struct EntityObj *)node->ptr;
    rs0 = (u32)child;

    PIN012();
    car_powerup_find_target(arg0, 1.0f, 3.125f, container, (f32 *)sp60, (f32 *)sp50, (f32 *)sp70);
    PIN012();
    track_query_ground((u16 **)&status, (f32 *)sp50, NULL);

    if (status == 0) {
        return;
    }

    PIN012();
    obj = (struct EntityObj *)phys_prop_spawn((void *)&D_001F0F60, child, sp50, sp60, 4, 0, 0);
    if (obj == NULL) {
        return;
    }

    rs0 = (u32)obj;
    if (mode == 0) {
        obj->subA8->flags38 |= 4;
    } else if (mode == 7) {
        obj->subA8->flags38 |= 8;
    } else if (mode == 2) {
        obj->subA8->flags38 |= 0x10;
    }

    obj->subA8->unk3c = D_001F22B8;
    obj->subA8->unk48 = container->target;
    obj->flagsF0 |= 6;
    obj->subA8->func1 = (void *)func_001470F0;
    obj->subA8->sub3->func = (void *)func_00147140;
    *(u32 *)&obj->subA8->sub2->unk15c = 0x42343950;   /* 45.056 */
    obj->subA8->unk30 = 0;

    if (mode == 2) {
        PIN012();
        obj->unk110 = fx_spawn_timed_burst((u32)&obj->sub10);
        obj->unk10C = NULL;
    } else {
        cfg.vf0[0] = 0.0f;
        cfg.vf0[1] = 0.0f;
        cfg.vf0[2] = 0.0f;
        cfg.vf0[3] = 1.0f;
        cfg.f10 = 0.0625f;      /* 0x3D800000 */
        cfg.f14 = 0.03125f;     /* 0x3D000000 */
        cfg.f18 = 0.5f;
        cfg.f1C = 0.3f;
        cfg.zero20 = 0;
        cfg.zero24 = 0;
        cfg.zero28 = 0;
        cfg.zero2C = 0;
        cfg.zero30 = 0;
        cfg.zero34 = 0;
        cfg.zero38 = 0;
        cfg.f3C = 0.1f;         /* 0x3DCCCCCD */
        cfg.zero40 = 0;
        cfg.zero44 = 0;
        cfg.f48 = 0.0625f;      /* 0x3D800000 */
        cfg.zero4C = 0;
        cfg.zero50 = 0;
        cfg.zero54 = 0;
        cfg.zero58 = 0;
        cfg.zero5C = 0;
        cfg.zero60 = 0;
        cfg.val64 = 0x10;
        cfg.targetPtr = &obj->sub10;

        PIN012();
        obj->unk10C = fx_spark_spawn(&cfg);
        obj->unk110 = NULL;
    }

    if (D_001F21C0->val != 0) {
        struct EntityTarget *target = container->target;
        if (target != NULL && target->type_c6 == 1) {
            /* the original reuses s2 = b and s1 = i */
            rs2 = *target->pByte;
            rs1 = 0;
            while ((s32)rs1 < D_001F27D0[rs2]) {
                if (D_001F22B8 == D_001F2750[rs2][rs1]) {
                    PIN012();
                    cam_target_rig_attach(rs2, (s32)obj, 2.0f);
                }
                rs1++;
            }
        }
    }
}

_Static_assert(__builtin_offsetof(struct UnknownSub, unk30) == 0x30, "30");
_Static_assert(__builtin_offsetof(struct UnknownSub, unk48) == 0x48, "48");
_Static_assert(__builtin_offsetof(struct SparkConfig, val64) == 0x64, "64");
_Static_assert(__builtin_offsetof(struct EntityObj, flagsF0) == 0xF0, "f0");
_Static_assert(__builtin_offsetof(struct EntityObj, unk110) == 0x110, "110");
_Static_assert(__builtin_offsetof(struct EntityTarget, pByte) == 0x158, "158");
