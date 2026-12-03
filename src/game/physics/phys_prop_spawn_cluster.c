/* @orig func_0014B4F0 0x0014B4F0 */
#include "ps2types.h"

/*
 * func_0014B4F0
 * Spawns and initializes game objects/particles based on configuration data.
 */

extern void *heap_alloc(u32, u32, u32); /* func_00120E60 */
extern void heap_free(void *); /* func_00121230 */
extern u32  math_rand_next_b(void); /* func_00127E70 */
extern void *phys_prop_spawn(void *a0, void *a1, void *a2, void *a3, s32 a4, void *a5, s32 a6); /* func_0014AFE0 */
extern f32 track_query_ground(u16 **pLastPoly, f32 *pos, f32 *outNormal); /* func_00162670 */
extern void render_obj_copy_instances(void *, s32, void *); /* func_0016A380 */

/* The original uses only $f0-$f4, so callee-saved $f20+ keep the CALLER's values across every call here.
   Callees (func_00162670 via 0016C150) spill $f20/$f21 to stack slots that are later memcpy'd into
   objects (func_0014C510): if GCC parked constants in $f20+, that stale stack data differs.
   Reserving them file-wide keeps GCC off them entirely. */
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

extern u8 D_001EA780[];
extern u32 D_001F22B8;

struct ConfigEntry {
    u32 flags;          /* 0x00 */
    u8  type;           /* 0x04 */
    u8  pad5[3];
    f32 scale;          /* 0x08 */
    f32 unk0C;          /* 0x0C */
    f32 unk10;          /* 0x10 */
    f32 unk14;          /* 0x14 */
    f32 unk18;          /* 0x18 */
    f32 minSpeed;       /* 0x1C - unused/pad */
    f32 baseSpeed;      /* 0x20 */
    f32 speedRange;     /* 0x24 */
    f32 baseY;          /* 0x28 */
    f32 rangeY;         /* 0x2C */
    f32 baseRot;        /* 0x30 */
    f32 rangeRot;       /* 0x34 */
    u8  pad38[12];
    s32 parentIndex;    /* 0x44 */
};

struct SpawnParams {
    u8  pad00[0x20];    /* 0x00 (sp+0xc0) */
    u8  type;           /* 0x20 (sp+0xe0) */
    u8  pad21[15];
    f32 scaleVec[4];    /* 0x30 (sp+0xf0) */
    f32 density;        /* 0x40 (sp+0x100) */
    f32 scaleX;         /* 0x44 (sp+0x104) */
    f32 scaleY;         /* 0x48 (sp+0x108) */
    f32 scaleZ;         /* 0x4C (sp+0x10c) */
    f32 unk10;          /* 0x50 (sp+0x110) */
    u32 flags;          /* 0x54 (sp+0x114) */
    u32 unk18;          /* 0x58 (sp+0x118) */
    u32 pad5C;          /* 0x5C (sp+0x11c) */
};

static inline __attribute__((always_inline)) f32 get_random_float(void) {
    u32 r = math_rand_next_b();
    union {
        u32 u;
        f32 f;
    } pun;
    pun.u = ((r << 9) >> 9) | 0x3F800000;
    return pun.f - 1.0f;
}

void phys_prop_spawn_cluster(void *matrix, void *ctx, u32 param3, float *offsetVec, s32 configIndex, u32 extraParam) {
    s32 checkVal = 0;
    s32 trackedCount = 0;
    s32 effectiveConfig;
    struct ConfigEntry *cfgTable;
    struct ConfigEntry *cfg;
    struct SpawnParams spawnParams __attribute__((aligned(16)));
    void *trackedList[32];

    track_query_ground((u16 **)&checkVal, (f32 *)param3, 0);
    if (checkVal == 0) {
        return;
    }

    cfgTable = (struct ConfigEntry *)D_001EA780;
    effectiveConfig = configIndex;
    if (cfgTable[configIndex].parentIndex >= 0) {
        effectiveConfig = cfgTable[configIndex].parentIndex;
    }

    cfg = &cfgTable[effectiveConfig];

    /* Original only writes 0x20, 0x30..0x58; 0x21..0x2F and 0x5C stay stale. */
    spawnParams.type = cfg->type;
    spawnParams.scaleVec[0] = 1.0f;
    spawnParams.scaleVec[1] = 1.0f;
    spawnParams.scaleVec[2] = 1.0f;
    spawnParams.scaleVec[3] = 0.0f;

    spawnParams.scaleX = cfg->scale;
    spawnParams.scaleY = cfg->unk0C;
    spawnParams.scaleZ = cfg->unk10;
    spawnParams.unk10  = cfg->unk14;
    spawnParams.density = (cfg->unk18 * 4.448f * 209.97f * 0.0009765625f) / 2.0115292f;
    spawnParams.flags = 0;
    spawnParams.unk18 = 0;

    if (cfg->flags & 8) {
        spawnParams.flags |= 2;
    }

    if (*(void **)((u8 *)ctx + 0xC) == NULL) {
        phys_prop_spawn(matrix, ctx, (void *)param3, offsetVec, effectiveConfig, &spawnParams, 0);
    } else {
        s32 totalSpawns = **(s32 **)((u8 *)ctx + 0xC);
        s32 i = 0;

        while (i < totalSpawns) {
            u8 *item = (u8 *)heap_alloc(0x80, 2, 0x40);
            float dir[4] __attribute__((aligned(16)));
            f32 norm;
            f32 speed;
            f32 lenSq;
            u8 *obj;
            f32 r;

            if (item == NULL) {
                return;
            }

            render_obj_copy_instances(ctx, i, item);

            /* Normalize vector at item + 0x30 and scale by random speed */
            {
                f32 *v = (f32 *)(item + 0x30);
                lenSq = v[0] * v[0] + v[1] * v[1] + v[2] * v[2];
                norm = (lenSq > 0.0f) ? (ps2_rsqrt_div_rz(1.0f, lenSq)) : 0.0f;
                r = get_random_float();
                speed = cfg->baseSpeed + cfg->speedRange * r;

                dir[0] = v[0] * norm * speed;
                dir[1] = v[1] * norm * speed;
                dir[2] = v[2] * norm * speed;
                dir[3] = 0.0f;
            }

            /* Transform dir by matrix (rotation) */
            {
                f32 *m = (f32 *)matrix;
                f32 tx = dir[0] * m[0] + dir[1] * m[4] + dir[2] * m[8];
                f32 ty = dir[0] * m[1] + dir[1] * m[5] + dir[2] * m[9];
                f32 tz = dir[0] * m[2] + dir[1] * m[6] + dir[2] * m[10];
                dir[0] = tx;
                dir[1] = ty;
                dir[2] = tz;
            }

            if (*(f32 *)(item + 0x40) < 0.003125f ||
                *(f32 *)(item + 0x44) < 0.003125f ||
                *(f32 *)(item + 0x48) < 0.003125f) {
                spawnParams.unk10 = 2.0f;
            } else {
                spawnParams.unk10 = cfg->unk14;
            }

            r = get_random_float();
            dir[1] += cfg->baseY + cfg->rangeY * r;

            if (offsetVec != NULL) {
                dir[0] += offsetVec[0];
                dir[1] += offsetVec[1];
                dir[2] += offsetVec[2];
                dir[3] += offsetVec[3];
            }

            obj = (u8 *)phys_prop_spawn(matrix, item, (void *)param3, dir, effectiveConfig, &spawnParams, 0);
            if (obj == NULL) {
                heap_free(item);
                return;
            }

            *(u32 *)(obj + 0xF0) |= 0x80000000;
            if (cfg->flags & 0x10) {
                *(u32 *)(obj + 0xF0) |= 0x38;
            }

            {
                u8 *sub = *(u8 **)(*(u8 **)(obj + 0xA8) + 0xC);
                *(f32 *)(sub + 0x80) = cfg->baseRot + cfg->rangeRot * get_random_float();
                *(f32 *)(sub + 0x84) = cfg->baseRot + cfg->rangeRot * get_random_float();
                *(f32 *)(sub + 0x88) = cfg->baseRot + cfg->rangeRot * get_random_float();
                *(u32 *)(sub + 0x8C) = 0;
            }

            if (configIndex == 0xB) {
                u8 *a8 = *(u8 **)(obj + 0xA8);
                *(u32 *)(a8 + 0x1C) |= 0x20000;
                *(u32 *)(a8 + 0x3C) = D_001F22B8;
                *(u32 *)(a8 + 0x48) = extraParam;
                *(u32 *)(*(u8 **)(a8 + 0xC) + 0x15C) = 0x42343950;
            }

            if (totalSpawns >= 6) {
                if (trackedCount < 32) {
                    trackedList[trackedCount++] = obj;
                } else {
                    *(u32 *)(obj + 0xD4) |= 2;
                }
            }

            i++;
        }

        if (totalSpawns >= 6) {
            f32 sum = 0.0f;
            f32 maxVal = 0.0f;
            f32 minVal = 1.0f;
            f32 avg;
            f32 thresholdLow;
            f32 thresholdHigh;

            for (i = 0; i < trackedCount; i++) {
                f32 val = *(f32 *)((u8 *)trackedList[i] + 0x74);
                if (val < minVal) {
                    minVal = val;
                }
                if (val > maxVal) {
                    maxVal = val;
                }
                sum += val;
            }

            avg = sum * (1.0f / (f32)trackedCount);
            thresholdLow = minVal;
            thresholdHigh = avg;

            if (trackedCount > 10) {
                thresholdHigh = avg + (maxVal - avg) * 0.5f;
                thresholdLow = minVal + (avg - minVal) * 0.5f;
            }

            for (i = 0; i < trackedCount; i++) {
                u8 *obj = (u8 *)trackedList[i];
                f32 val = *(f32 *)(obj + 0x74);

                if (val < thresholdLow) {
                    *(u32 *)(obj + 0xD4) |= 2;
                } else if (val < thresholdHigh) {
                    *(u32 *)(obj + 0xD4) &= ~8;
                }
            }
        }
    }
}
