/* @orig func_001CD9F0 0x001CD9F0 */
#include "ps2types.h"

/*
 * Structure declarations and external definitions
 */

extern void fx_spark_emitter_render(u32);
extern u8* D_000033A0; /* gp-relative pointer / base address accessed via 0x33a0($gp) */

typedef struct Vec4 {
    f32 x, y, z, w;
} Vec4;

typedef struct Matrix4x4 {
    Vec4 row[4];
} Matrix4x4;

typedef struct ParticleEntry {
    Vec4 pos;          /* 0x00 - 0x0F */
    u32 unk10;         /* 0x10 */
    u32 unk14;         /* 0x14 */
    u32 unk18;         /* 0x18 */
    f32 unk1c;         /* 0x1c */
    u32 unk20;         /* 0x20 */
    u8  unk24;         /* 0x24 */
    u8  unk25;         /* 0x25 */
    u8  unk26;         /* 0x26 */
    u8  pad27;         /* 0x27 */
    u32 pad28[2];      /* 0x28 - 0x2F (total size 0x30 = 48 bytes) */
} ParticleEntry;

typedef struct ParticleManager {
    ParticleEntry entries[160]; /* 160 * 0x30 = 0x1E00 */
    s32 count;                  /* offset 0x1E00 */
} ParticleManager;

typedef struct SubItem {
    u32 pad0[8];
    u32 target;        /* 0x20 */
    u32 pad24[6];
    u32 id;            /* 0x3c */
} SubItem;

typedef struct Context {
    u32 pad0[2];
    Matrix4x4 *matrix; /* 0x08 */
    u32 pad0c[5];
    SubItem items[1];  /* 0x20 array of items with stride 0x20, item[i] is at 0x20 + i * 0x20 */
    /* Context layout notes:
     * item[i] starts at: context + 0x20 + i * 0x20.
     * item[i].target is at +0x20 -> context + 0x20 + i*0x20
     * item[i].id is at +0x3c -> context + 0x20 + i*0x20 + 0x1c
     * offset 0x80: s32 count
     * offset 0x8c: f32 floatA
     * offset 0x90: f32 floatB
     */
} Context;

/*
 * func_001CD9F0
 * Iterates through items in param_1, transforms positions via COP2 matrix-vector multiply,
 * adds up to two entries to a global particle manager, and calls func_001733A0 on each active item.
 */
void fx_orbit_render(u8 *param_1)
{
    s32 i;
    s32 count = *(s32 *)(param_1 + 0x80);

    for (i = 0; i < count; i++) {
        u8 *itemBase = param_1 + i * 0x20;
        u8 *targetObj = *(u8 **)(itemBase + 0x20);

        if (targetObj == NULL) {
            continue;
        }

        {
            Matrix4x4 *mat = *(Matrix4x4 **)(param_1 + 0x08);
            Vec4 *srcVec = (Vec4 *)(targetObj + 0x90);
            Vec4 transPos;
            u32 itemId;
            ParticleManager *pm;
            s32 pCount;

            /*
             * Original COP2 VU0 macro instructions:
             * lqc2 to load matrix rows and vector,
             * vmulabc / vmaddabc / vmaddbc transform,
             * sqc2 result into stack at sp+0x30.
             */
            ps2_vmul_mat4x4_v4((f32 *)&transPos, (const f32 *)mat, (const f32 *)srcVec);

            itemId = *(u32 *)(itemBase + 0x3c);
            pm = (ParticleManager *)D_000033A0;
            pCount = pm->count;

            if (pCount < 160) {
                ParticleEntry *entry = &pm->entries[pCount];
                pm->count = pCount + 1;

                entry->unk10 = itemId;
                entry->unk14 = 0;
                entry->pos = transPos;
                entry->unk18 = 0;
                entry->unk1c = *(f32 *)(param_1 + 0x8c);
                entry->unk20 = 0;
                entry->unk24 = 0;
                entry->unk26 = 0;
                entry->unk25 = 1;
            }

            itemId = *(u32 *)(param_1 + i * 0x20 + 0x3c);
            pm = (ParticleManager *)D_000033A0;
            pCount = pm->count;

            if (pCount < 160) {
                ParticleEntry *entry = &pm->entries[pCount];
                pm->count = pCount + 1;

                entry->unk10 = itemId;
                entry->unk14 = 0;
                entry->pos = transPos;
                entry->unk18 = 0;
                entry->unk1c = *(f32 *)(param_1 + 0x90);
                entry->unk20 = 0x3fc90fdb; /* ~1.57079632679f (pi / 2) */
                entry->unk24 = 0;
                entry->unk26 = 0;
                entry->unk25 = 4;
            }

            fx_spark_emitter_render(*(u32 *)(param_1 + i * 0x20 + 0x20));
        }
    }
}
