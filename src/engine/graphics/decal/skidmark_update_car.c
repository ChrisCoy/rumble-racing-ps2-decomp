/* @orig func_0015F700 0x0015F700 */
#include "ps2types.h"

/* Callee declarations */
extern void skidmark_commit_strip_segment(void *obj, s32 a1, s32 a2);
extern void skidmark_update_wheel(f32 arg0, void *ctx, s32 flag);
extern void skidmark_step_strip(void *obj, void *vec1, void *vec2);
extern void skidmark_flush_strip(void *obj, void *vec1, void *vec2);

/* External data tables at 0x001ea310 and 0x001ea4a0 */
extern u8 D_001EA310[];
extern u8 D_001EA4A0[];

struct SubData {
    u8 pad0[4];
    u8 byte4;
    u8 byte5;
    u8 pad6[2];
    f32 float8;
    f32 floatC;
    u8 pad10[4];   /* entry stride is 20 bytes */
};

/*
 * func_0015F700:
 * Updates animation/state timers, blends animation blend factor,
 * selects state index (offset 0x40), and handles transitions or copying transform vectors.
 */
void skidmark_update_car(void *obj, f32 dt)
{
    u8 *p = (u8 *)obj;
    struct SubData *entry = (struct SubData *)0;
    f32 targetF5;
    f32 f4;
    f32 factor;

    if (p[0x31] & 2) {
        u8 idx = p[0x30];
        if (idx < 20) {
            entry = (struct SubData *)&D_001EA310[idx * sizeof(struct SubData)];
        }
    } else {
        u8 idx = p[0x30];
        if (idx < 19) {
            entry = (struct SubData *)&D_001EA4A0[idx * sizeof(struct SubData)];
        }
    }

    if (p[0x90] != 0) {
        p[0x31] = 0;
        p[0x90] = 0;
    }

    if (p[0x31] != 0) {
        f32 c = entry->floatC;
        if (c == 0.0f) {
            f32 cur = *(f32 *)&p[0x48];
            if (cur != 0.0f) {
                f32 step = dt * 2.0f;
                if (cur <= step) {
                    *(f32 *)&p[0x48] = 0.0f;
                    p[0x76] = 0;
                } else {
                    *(f32 *)&p[0x48] = cur - step;
                }
            }
        } else {
            *(f32 *)&p[0x48] = c;
        }
        targetF5 = entry->float8;
    } else {
        f32 cur = *(f32 *)&p[0x48];
        if (cur != 0.0f) {
            f32 step = dt * 2.0f;
            if (cur <= step) {
                *(f32 *)&p[0x48] = 0.0f;
            } else {
                *(f32 *)&p[0x48] = cur - step;
            }
        }
        targetF5 = 0.0f;
    }

    f4 = targetF5 + (*(f32 *)&p[0x34] + *(f32 *)&p[0x48]);
    if (*(u32 *)&p[0x628] & 1) {
        f4 += 0.9f;
    }

    factor = *(f32 *)&p[0x624] * *(f32 *)&p[0x84] * 0.02f;
    if (factor > 1.0f) {
        f4 *= factor;
    }

    if (f4 > 1.0f) {
        f4 = 1.0f;
    }

    *(f32 *)&p[0x44] = f4 * *(f32 *)&p[0x3c];

    if (p[0x31] != 0) {
        if (*(u32 *)&p[0x628] & 1) {
            p[0x40] = 10;
        } else if (*(f32 *)&p[0x34] != 0.0f) {
            p[0x40] = entry->byte4;
        } else if (targetF5 != 0.0f) {
            p[0x40] = entry->byte5;
        } else if (*(f32 *)&p[0x48] != 0.0f) {
            p[0x40] = 4;
        } else {
            p[0x40] = 0;
        }
    } else {
        p[0x40] = 0;
    }

    if (*(s32 *)&p[0x88] == 0) {
        if (*(f32 *)&p[0x34] != 0.0f || *(f32 *)&p[0x48] != 0.0f || targetF5 != 0.0f) {
            *(u128 *)&p[0x60] = *(u128 *)&p[0x10];
        }
    } else if (p[0x41] != p[0x40]) {
        skidmark_step_strip(p, &p[0x10], &p[0x20]);
        if (p[0x40] != 0) {
            skidmark_flush_strip(p, &p[0x10], &p[0x20]);
        }
    } else {
        s16 idx16 = *(s16 *)&p[0x74];
        u8 *table = *(u8 **)&p[0x8c];
        if (table[idx16 * 26 + 4] != 0) {
            /* flag = 0 only when nothing is active: mode != 10 and all three speeds are zero */
            s32 flag = 1;
            if (p[0x40] != 10 && *(f32 *)&p[0x34] == 0.0f &&
                *(f32 *)&p[0x48] == 0.0f && targetF5 == 0.0f) {
                flag = 0;
            }
            skidmark_update_wheel(dt, p, flag);
        }
    }

    p[0x41] = p[0x40];
    p[0x39] = p[0x30];
    skidmark_commit_strip_segment(p, 0, 1);
}
