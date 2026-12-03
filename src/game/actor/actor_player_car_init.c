/* @orig func_0017A680 0x0017A680 */
#include "ps2types.h"

/*
 * func_0017A680
 *
 * Initializes car/driver state, allocates an auxiliary buffer/descriptor via
 * func_00120E60, updates car difficulty/stats depending on game modes and globals,
 * invokes func_00175790, and sets up tire/physics parameters based on vehicle metrics.
 */

/* Callee declarations */
extern void *heap_alloc(u32 size, u32 param_2, u32 alignment); /* func_00120E60 */
extern void car_actor_init(void *param_1, void *param_2); /* func_00175790 */

/* Global variables and arrays resolved at link time */
extern u8 D_001F2171[];
extern void *D_001F22A0[];
extern u8 D_0022871A;
extern struct GameContext {
    u32 unk0[10];
    s32 unk28;
    s32 unk2C;
} *D_001F21C0;
extern u8 D_0022887B[];
extern u8 D_0022887A;
extern u32 D_001F27D0[];
extern u8 D_001F2173[];
extern s32 D_001F21D0;

struct UnkTrackInfo {
    u8 pad0[0x30];
    f32 unk30;
};

struct UnkCarSub {
    u8 pad0[0x7c];
    struct UnkTrackInfo *track_info;
    u8 pad80[0x9e4 - 0x80];
    f32 unk9E4;
    f32 unk9E8;
};

struct UnkCar {
    u8 pad0[0xec];
    struct UnkCarSub *sub;
    u8 padF0[0x114 - 0xF0];
    f32 unk114;
    f32 unk118;
    u8 pad11C[0x137 - 0x11C];
    u8 unk137;
    u8 pad138[0x158 - 0x138];
    void *aux;
};

struct UnkAux {
    s8 id;
    u8 val1;
    u8 pad2;
    u8 pad3;
    u8 pad4[4];
    u32 unk08;
    u32 unk0C;
    u32 unk10;
    u32 unk14;
    s32 unk18;
    s32 unk1C;
    u8 pad20[8];
    s32 unk28;
    u8 pad2C[4];
    u32 unk30;
    u8 pad34[4];
    u32 unk38;
    u32 unk3C;
};

struct UnkArrayEntry {
    u8 pad0[0x20];
    u32 unk20;
    u8 pad24[0x1c];
    u32 unk40;
    u32 unk44;
    u32 unk48;
    u32 unk4C;
    u32 unk50;
    u32 unk54;
    u32 unk58;
};

extern struct UnkArrayEntry D_001F22D0[];

/* The original never touches s4..s8 / $f20+ (callees spill whatever they hold). */
register u32 __res_s4 __asm__("$20");
register u32 __res_s5 __asm__("$21");
register u32 __res_s6 __asm__("$22");
register u32 __res_s7 __asm__("$23");
register u32 __res_s8 __asm__("$30");
register f32 __res_f20 __asm__("$f20");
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

void actor_player_car_init(struct UnkCar *car, void *param_2)
{
    /* Like the original: s3 = car, s2 = param_2, s0 = id, s1 = id * 4 at both calls (callees spill them). */
    register u32 rs3 __asm__("$19") = (u32)car;
    register u32 rs2 __asm__("$18") = (u32)param_2;
    register s32 rs0 __asm__("$16");
    register u32 rs1 __asm__("$17");
    s32 index;
    s8 id;
    struct UnkAux *aux;
    struct UnkCarSub *sub;
    f32 f_clamp;
    f32 f_val;
    f32 f_calc;
    s32 *pSubPtr = *(s32 **)((u8 *)param_2 + 8);
    s32 raw_id = *pSubPtr;

    id = D_001F2171[(raw_id - 10000) * 8];
    index = (s32)id;
    rs0 = index;
    rs1 = (u32)index << 2;

    D_001F22A0[index] = car;

    __asm__ volatile("" :: "r"(rs0), "r"(rs1), "r"(rs2), "r"(rs3));
    aux = (struct UnkAux *)heap_alloc(0x40, 2, 0x10);
    car->aux = aux;

    aux->unk28 = -1;
    aux->unk1C = -1;
    aux->unk18 = -1;
    aux->unk30 = 0;

    if (D_0022871A < 2) {
        if (D_001F21C0->unk2C == 0 || (D_0022887A & 0xF0) == 0) {
            aux->val1 = D_0022887A & 0xF;
        } else {
            aux->val1 = (D_0022887A >> 4) - 1;   /* lbu + sra: unsigned */
        }
    } else {
        if (D_001F21C0->unk2C == 0 || (D_0022887B[id] & 0xF0) == 0) {
            aux->val1 = D_0022887B[id] & 0xF;
        } else {
            aux->val1 = (D_0022887B[id] >> 4) - 1;
        }
    }

    if (aux->val1 >= 3) {
        aux->val1 = 2;
    }

    aux->id = id;
    aux->unk14 = 0;
    aux->unk10 = 0;
    aux->unk0C = 0;
    aux->pad3 = 0;
    aux->pad4[3] = 0;
    aux->pad4[2] = 0;
    aux->pad4[1] = 0;
    aux->pad4[0] = 0;
    aux->unk38 = 0;
    aux->unk3C = 0;

    if (D_001F21C0->unk2C == 0) {
        D_001F27D0[index] = 0;
    }

    if (D_001F21C0->unk28 == 1) {
        aux->unk08 = 180000;
    } else {
        aux->unk08 = 0;
    }

    __asm__ volatile("" :: "r"(rs0), "r"(rs1), "r"(rs2), "r"(rs3));
    car_actor_init(car, param_2);

    {
        u8 diff = D_001F2173[(u32)car->unk137 * 8];
        if (diff == 2) {
            car->unk114 = 180.0f; /* 0x43340000 */
        } else if (diff == 1) {
            car->unk114 = 160.0f; /* 0x43200000 */
        } else if (diff == 0) {
            car->unk114 = 140.0f; /* 0x430c0000 */
        }
    }

    sub = car->sub;
    f_val = sub->track_info->unk30;

    if (f_val > 15.7695885f) {
        f_clamp = 15.7695885f;
    } else if (f_val < 3.754664f) {
        f_clamp = 3.754664f;
    } else {
        f_clamp = f_val;
    }

    sub->unk9E4 = car->unk114 * 93.8666f * 0.0008f + 0.056319956f;

    f_calc = sub->unk9E4;
    if (f_calc > f_clamp) {
        sub->unk9E8 = (f_calc - f_clamp) / (15.7695885f - f_clamp) + 1.0f;
    } else {
        sub->unk9E8 = (f_calc - 3.754664f) / (f_clamp - 3.754664f);
    }

    car->unk118 = car->unk114 * 93.8666f * 0.0008f;

    D_001F21D0++;

    if (D_001F21C0->unk2C == 0) {
        s32 off = (index * 2 + index) << 3;
        s32 idx23 = off - index;
        u32 *pArr = (u32 *)((u8 *)&D_001F22D0[0] + idx23 * 4);

        pArr[8] = 0;  /* 0x20 */
        pArr[16] = 0; /* 0x40 */
        pArr[16] = 0; /* 0x40 (0xc20) */
        pArr[17] = 0; /* 0xc24 */
        pArr[18] = 0; /* 0xc28 */
        pArr[19] = 0; /* 0xc2c */
        pArr[20] = 0; /* 0xc30 */
        pArr[21] = 0; /* 0xc34 */
        pArr[22] = 0; /* 0xc38 */
    }
}
