/* @orig func_0012ECF0 0x0012ECF0 */
#include "ps2types.h"

/*
 * func_0012ECF0:
 * Initializes or updates several light / material color and position parameter blocks
 * depending on a global index (D_001EA2F4) and condition flags (D_001F21BF, D_001F21BE).
 * Clears high bit / flags at offset 4 and copies 128-bit vector parameters (diffuse,
 * ambient, specular/direction) to respective tables at offsets from base 0x001E0000.
 */

extern s32 D_001EA2F4;
extern u8 D_001F21BE;
extern u8 D_001F21BF;

typedef struct LightEntry {
    u32 unk00;
    u32 flags;
    u8 pad08[0x30 - 0x08];
    f32 color1[4];
    f32 color2[4];
    f32 color3[4];
} LightEntry;

static inline void update_entry(LightEntry *volatile entry, const f32 *c1, const f32 *c2, const f32 *c3_true, const f32 *c3_false) {
    int i;
    entry->flags &= 0x7FFFFFFF;   /* dsll32 1 / dsrl32 1: logical, clears bit 31 */
    for (i = 0; i < 4; i++) {
        entry->color1[i] = c1[i];
        entry->color2[i] = c2[i];
    }
    if (D_001F21BF == 0 || D_001F21BE != 0) {
        for (i = 0; i < 4; i++) {
            entry->color3[i] = c3_true[i];
        }
    } else {
        for (i = 0; i < 4; i++) {
            entry->color3[i] = c3_false[i];
        }
    }
}

void fx_init_track_lighting(void) {
    f32 col_zero[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
    f32 col_vf0[4] = { 0.0f, 0.0f, 0.0f, 1.0f };       /* sqc2 $vf0 */
    f32 col_3e80[4] = { 0.0f, 0.0f, 0.0f, 0.25f };
    f32 col_3eb3[4] = { 0.0f, 0.0f, 0.0f, 0.35f };
    f32 col_4000[4] = { 0.0f, 0.0f, 0.0f, 2.0f };
    f32 col_3f00[4] = { 0.0f, 0.0f, 0.0f, 0.5f };

    /* Entry 1 */
    {
        LightEntry *entry = (D_001EA2F4 < 0x24) ? (LightEntry *)0 : (LightEntry *)0x001E15A0;
        f32 c1[4] = { 0.99f, 0.99f, 0.99f, 0.3f };
        update_entry(entry, c1, col_zero, col_vf0, col_3e80);
    }

    /* Entry 2 */
    {
        LightEntry *entry = (D_001EA2F4 < 0x2B) ? (LightEntry *)0 : (LightEntry *)0x001E1920;
        f32 c1[4] = { 0.99f, 0.99f, 0.99f, 0.3f };
        update_entry(entry, c1, col_zero, col_vf0, col_3e80);
    }

    /* Entry 3 */
    {
        LightEntry *entry = (D_001EA2F4 < 0x2C) ? (LightEntry *)0 : (LightEntry *)0x001E19A0;
        f32 c1[4] = { 0.99f, 0.99f, 0.99f, 0.3f };
        update_entry(entry, c1, col_zero, col_4000, col_3e80);
    }

    /* Entry 4 */
    {
        LightEntry *entry = (D_001EA2F4 < 0x35) ? (LightEntry *)0 : (LightEntry *)0x001E1E20;
        f32 c1[4] = { 0.65f, 0.65f, 1.0f, 0.5f };
        update_entry(entry, c1, col_zero, col_3f00, col_3e80);
    }

    /* Entry 5 */
    {
        LightEntry *entry = (D_001EA2F4 < 0x36) ? (LightEntry *)0 : (LightEntry *)0x001E1EA0;
        f32 c1[4] = { 0.65f, 0.65f, 1.0f, 0.75f };
        update_entry(entry, c1, col_zero, col_3f00, col_3eb3);
    }

    /* Entry 6 */
    {
        LightEntry *entry = (D_001EA2F4 < 0x3A) ? (LightEntry *)0 : (LightEntry *)0x001E20A0;
        f32 c1[4] = { 0.162109375f, 0.169921875f /* 0x3E2E0000 */, 0.02734375f, 0.5f };
        update_entry(entry, c1, col_zero, col_3f00, col_3e80);
    }

    /* Entry 7 */
    {
        LightEntry *entry = (D_001EA2F4 < 0x3B) ? (LightEntry *)0 : (LightEntry *)0x001E2120;
        f32 c1[4] = { 0.162109375f, 0.169921875f /* 0x3E2E0000 */, 0.02734375f, 0.5f };
        update_entry(entry, c1, col_zero, col_3f00, col_3eb3);
    }
}
