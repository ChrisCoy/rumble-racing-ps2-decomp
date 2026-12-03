/* @orig func_00135B70 0x00135B70 */
#include "ps2types.h"

/*
 * func_00135B70 (0x00135B70)
 *
 * Spawns up to three entries in a global particle/effect array (max 0xa0 = 160 entries)
 * with base address at D_000033a0, copying a 16-byte vector from param_1 + 0x50 and
 * configuring timing/color/flag parameters. Finally calls func_001CD9F0 if flag at +0x104
 * is set, and sets +0x108 to 1.
 */

struct EffectEntry {
    u32 pos[4];      /* 0x00 - 0x0C (copied via 128-bit quadword) */
    u32 unk10;       /* 0x10 */
    u32 color;       /* 0x14 */
    f32 param18;     /* 0x18 */
    f32 param1C;     /* 0x1C */
    u32 unk20;       /* 0x20 */
    u8 pad24;        /* 0x24 */
    u8 type25;       /* 0x25 */
    u8 active26;     /* 0x26 */
    u8 pad27;        /* 0x27 */
    u8 pad28[8];     /* 0x28 - 0x2F (total size 0x30 bytes) */
};

struct EffectSystem {
    struct EffectEntry entries[160]; /* 160 * 0x30 = 0x1E00 */
    s32 count;                       /* 0x1E00 */
};

struct Object {
    u8 pad0[0x50];
    u128 pos;                        /* 0x50 */
    u8 pad60[0x98];
    f32 scale;                       /* 0xF8 */
    u8 padFC[8];
    s32 trigger;                     /* 0x104 */
    s32 state;                       /* 0x108 */
};

/* gp+0x33a0 holds a POINTER to the effect system (lw, not addiu) */
extern struct EffectSystem *D_000033a0;
#define FX (*D_000033a0)
extern void fx_orbit_render(u8 *param_1); /* func_001CD9F0 */

void car_fx_emit_glow_burst(struct Object *obj) {
    f32 scale = obj->scale;

    if (FX.count < 0xa0) {
        s32 idx = FX.count++;
        struct EffectEntry *e = &FX.entries[idx];
        e->unk10 = 0;
        e->color = 0x60ffa8a8;
        *(u128 *)&e->pos[0] = obj->pos;
        e->param18 = 0.0f;
        e->param1C = scale;
        e->unk20 = 0;
        e->pad24 = 0;
        e->active26 = 1;
        e->type25 = 2;
    }

    scale = obj->scale;
    if (FX.count < 0xa0) {
        s32 idx = FX.count++;
        struct EffectEntry *e = &FX.entries[idx];
        e->unk10 = 0;
        e->color = 0x60ffa8a8;
        *(u128 *)&e->pos[0] = obj->pos;
        e->param18 = scale + scale * 0.1f;
        e->param1C = scale;
        e->unk20 = 0;
        e->pad24 = 0;
        e->active26 = 1;
        e->type25 = 2;
    }

    if (FX.count < 0xa0) {
        s32 idx = FX.count++;
        struct EffectEntry *e = &FX.entries[idx];
        e->unk10 = 0;
        e->color = 0x80ffb8b8;
        *(u128 *)&e->pos[0] = obj->pos;
        e->param18 = obj->scale * 3.0f;
        e->param1C = 0.0f;
        e->unk20 = 0x3fc90fdb;
        e->pad24 = 0;
        e->active26 = 1;
        e->type25 = 4;
    }

    if (obj->trigger != 0) {
        fx_orbit_render((u8 *)obj->trigger);
    }
    obj->state = 1;
}
