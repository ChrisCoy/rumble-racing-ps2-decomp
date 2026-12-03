/* @orig func_0019D630 0x0019D630 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern f32 cosf(f32);
extern f32 libm_fabsf(f32);
extern f32 sinf(f32);
extern void particle_sys_render(void *view);

/*
 * Global variables
 */
extern f32 g_ui_scale_x;
extern f32 g_ui_scale_y;
extern f32 D_001ECC08;
extern f32 D_001ECC0C;
extern f32 D_001ECC10;
extern f32 D_001ECC14;
extern f32 D_001ECC18;
extern f32 D_001ECC1C;
extern f32 D_001ECC20;
extern f32 D_001ECC24;
extern f32 D_001ECC28;
extern s32 D_001F22B8;
extern s32 D_001F22C0;
extern u8 *D_001F4A90;

struct Particle {
    f32 pos_x;
    f32 pos_y;
    f32 pos_z;
    f32 pos_w;
    u32 color1;
    u32 color2;
    f32 scale_x;
    f32 scale_y;
    f32 rot;
    u8 pad24;
    u8 mode;
    u8 pad26;
    u8 pad27;
    u32 unk28;
    u32 unk2C;
};

static inline f32 clamp1(f32 val) {
    if (val <= 1.0f) {
        return val;
    }
    return 1.0f;
}

/*
 * func_0019D630:
 * Spawns a series of visual particles into the global particle buffer D_001F4A90,
 * applying time-varying oscillations, scales, and clamped color modulations.
 */
void ui_draw_focus_particles(f32 posX, f32 posY) {
    f32 c_r, c_g, c_b, c_a;
    f32 c2_r, c2_g, c2_b, c2_a;
    f32 pX, pY, pZ, pW;
    f32 timeStep;
    f32 osc;
    s32 timerDiv;
    s32 timerMod;
    s32 count;
    struct Particle *p;
    f32 s1, s2;
    f32 fInterp;

    c_r = D_001ECC28;
    c_g = D_001ECC1C;
    c_b = D_001ECC18;
    c_a = D_001ECC14;
    c2_r = D_001ECC10;
    pW = D_001ECC0C;
    pZ = D_001ECC08;

    pX = (posX + 0.5f) * 0.001953125f * g_ui_scale_x;
    pY = (posY + 0.5f) * 0.0022296545f * g_ui_scale_y;

    c2_g = D_001ECC20;
    c2_b = D_001ECC24;

    timerDiv = D_001F22B8 / 10;
    timeStep = (f32)timerDiv / 1000.0f;

    timerMod = timerDiv % 4000;
    if (timerMod < 2000) {
        timerMod = (timerDiv % 2000) - 1000;
    } else {
        timerMod = 1000 - (timerDiv % 2000);
    }
    osc = (f32)timerMod / 1000.0f;

    /* Particle 1 */
    s1 = g_ui_scale_x * 0.0390625f;
    count = *(s32 *)(D_001F4A90 + 0x1E00);
    if (count < 0xA0) {
        *(s32 *)(D_001F4A90 + 0x1E00) = count + 1;
        p = (struct Particle *)(D_001F4A90 + count * 0x30);
        p->pos_x = pX;
        p->pos_y = pY;
        p->pos_z = pZ;
        p->pos_w = pW;
        p->color1 = ((s32)(clamp1(D_001ECC1C) * 255.0f) << 25) |
                    (((s32)(clamp1(D_001ECC18) * 255.0f) & 0xFF) << 16) |
                    (((s32)(clamp1(D_001ECC14) * 255.0f) & 0xFF) << 8) |
                    ((s32)(clamp1(D_001ECC10) * 255.0f) & 0xFF);
        p->color2 = 0x38000000 |
                    (((s32)(clamp1(D_001ECC28) * 255.0f) & 0xFF) << 16) |
                    (((s32)(clamp1(c2_b) * 255.0f) & 0xFF) << 8) |
                    ((s32)(clamp1(c2_g) * 255.0f) & 0xFF);
        p->scale_x = s1;
        p->scale_y = 0.0f;
        p->rot = (f32)D_001F22C0 * 0.017453292f;
        p->pad24 = 0;
        p->mode = 12;
        p->pad26 = 0;
    }

    /* Particle 2 */
    s1 = ((f32)(D_001F22C0 % 40) * 0.1f + 28.0f) * 0.001953125f * g_ui_scale_x;
    count = *(s32 *)(D_001F4A90 + 0x1E00);
    if (count < 0xA0) {
        *(s32 *)(D_001F4A90 + 0x1E00) = count + 1;
        p = (struct Particle *)(D_001F4A90 + count * 0x30);
        p->pos_x = pX;
        p->pos_y = pY;
        p->pos_z = pZ;
        p->pos_w = pW;
        p->color1 = ((s32)(clamp1(c_g) * 255.0f) << 25) |
                    (((s32)(clamp1(c_b) * 255.0f) & 0xFF) << 16) |
                    (((s32)(clamp1(c_a) * 255.0f) & 0xFF) << 8) |
                    ((s32)(clamp1(c2_r) * 255.0f) & 0xFF);
        p->color2 = 0x18000000 |
                    (((s32)(clamp1(c_r) * 255.0f) & 0xFF) << 16) |
                    (((s32)(clamp1(c2_b) * 255.0f) & 0xFF) << 8) |
                    ((s32)(clamp1(c2_g) * 255.0f) & 0xFF);
        p->scale_x = s1;
        p->scale_y = 0.0f;
        p->rot = 0.0f;
        p->pad24 = 0;
        p->mode = 7;
        p->pad26 = 0;
    }

    /* Particle 3 */
    s1 = ((f32)(D_001F22C0 % 40) * 0.1f + 28.0f) * 0.001953125f * g_ui_scale_x;
    count = *(s32 *)(D_001F4A90 + 0x1E00);
    if (count < 0xA0) {
        *(s32 *)(D_001F4A90 + 0x1E00) = count + 1;
        p = (struct Particle *)(D_001F4A90 + count * 0x30);
        p->pos_x = pX;
        p->pos_y = pY;
        p->pos_z = pZ;
        p->pos_w = pW;
        p->color1 = ((s32)(clamp1(c_g) * 255.0f) << 25) |
                    (((s32)(clamp1(c_b) * 255.0f) & 0xFF) << 16) |
                    (((s32)(clamp1(c_a) * 255.0f) & 0xFF) << 8) |
                    ((s32)(clamp1(c2_r) * 255.0f) & 0xFF);
        p->color2 = 0x0E000000 |
                    (((s32)(clamp1(c_r) * 255.0f) & 0xFF) << 16) |
                    (((s32)(clamp1(c2_b) * 255.0f) & 0xFF) << 8) |
                    ((s32)(clamp1(c2_g) * 255.0f) & 0xFF);
        p->scale_x = s1;
        p->scale_y = 0.0f;
        p->rot = (f32)(D_001F22C0 / 10) * 0.017453292f;
        p->pad24 = 0;
        p->mode = 7;
        p->pad26 = 0;
    }

    /* Particle 4 */
    fInterp = (1.0f - libm_fabsf(osc)) * 0.06f + 0.06f;
    s1 = g_ui_scale_x * 0.0546875f;
    s2 = g_ui_scale_x * 0.05078125f;
    count = *(s32 *)(D_001F4A90 + 0x1E00);
    if (count < 0xA0) {
        *(s32 *)(D_001F4A90 + 0x1E00) = count + 1;
        p = (struct Particle *)(D_001F4A90 + count * 0x30);
        p->pos_x = pX;
        p->pos_y = pY;
        p->pos_z = pZ;
        p->pos_w = pW;
        p->color1 = ((s32)(clamp1(c_g) * 255.0f) << 25) |
                    (((s32)(clamp1(c_b) * 255.0f) & 0xFF) << 16) |
                    (((s32)(clamp1(c_a) * 255.0f) & 0xFF) << 8) |
                    ((s32)(clamp1(c2_r) * 255.0f) & 0xFF);
        p->color2 = ((s32)(clamp1(fInterp) * 255.0f) << 25) |
                    (((s32)(clamp1(c_r) * 255.0f) & 0xFF) << 16) |
                    (((s32)(clamp1(c2_b) * 255.0f) & 0xFF) << 8) |
                    ((s32)(clamp1(c2_g) * 255.0f) & 0xFF);
        p->scale_x = s1;
        p->scale_y = s2;
        p->rot = 0.5f;
        p->pad24 = 0;
        p->mode = 3;
        p->pad26 = 0;
    }

    /* Particle 5 */
    fInterp = (1.0f - libm_fabsf(osc)) * 0.06f + 0.06f;
    s1 = g_ui_scale_x * 0.05078125f;
    s2 = g_ui_scale_x * 0.046875f;
    count = *(s32 *)(D_001F4A90 + 0x1E00);
    if (count < 0xA0) {
        *(s32 *)(D_001F4A90 + 0x1E00) = count + 1;
        p = (struct Particle *)(D_001F4A90 + count * 0x30);
        p->pos_x = pX;
        p->pos_y = pY;
        p->pos_z = pZ;
        p->pos_w = pW;
        p->color1 = ((s32)(clamp1(fInterp) * 255.0f) << 25) |
                    (((s32)(clamp1(c_r) * 255.0f) & 0xFF) << 16) |
                    (((s32)(clamp1(c2_b) * 255.0f) & 0xFF) << 8) |
                    ((s32)(clamp1(c2_g) * 255.0f) & 0xFF);
        p->color2 = ((s32)(clamp1(c_g) * 255.0f) << 25) |
                    (((s32)(clamp1(c_b) * 255.0f) & 0xFF) << 16) |
                    (((s32)(clamp1(c_a) * 255.0f) & 0xFF) << 8) |
                    ((s32)(clamp1(c2_r) * 255.0f) & 0xFF);
        p->scale_x = s1;
        p->scale_y = s2;
        p->rot = 0.5f;
        p->pad24 = 0;
        p->mode = 3;
        p->pad26 = 0;
    }

    /* Adjust position 1 */
    pX -= osc * 0.035f * cosf(timeStep * 1.5707964f);
    pY -= osc * 0.035f * sinf(timeStep * 1.5707964f);

    /* Particle 6 */
    s1 = g_ui_scale_x * 0.033203125f;
    s2 = g_ui_scale_x * 0.029296875f;
    count = *(s32 *)(D_001F4A90 + 0x1E00);
    if (count < 0xA0) {
        *(s32 *)(D_001F4A90 + 0x1E00) = count + 1;
        p = (struct Particle *)(D_001F4A90 + count * 0x30);
        p->pos_x = pX;
        p->pos_y = pY;
        p->pos_z = pZ;
        p->pos_w = pW;
        p->color1 = ((s32)(clamp1(c_g) * 255.0f) << 25) |
                    (((s32)(clamp1(c_b) * 255.0f) & 0xFF) << 16) |
                    (((s32)(clamp1(c_a) * 255.0f) & 0xFF) << 8) |
                    ((s32)(clamp1(c2_r) * 255.0f) & 0xFF);
        p->color2 = 0x0E000000 |
                    (((s32)(clamp1(c_r) * 255.0f) & 0xFF) << 16) |
                    (((s32)(clamp1(c2_b) * 255.0f) & 0xFF) << 8) |
                    ((s32)(clamp1(c2_g) * 255.0f) & 0xFF);
        p->scale_x = s1;
        p->scale_y = s2;
        p->rot = 0.1f;
        p->pad24 = 0;
        p->mode = 3;
        p->pad26 = 0;
    }

    /* Particle 7 */
    s1 = g_ui_scale_x * 0.029296875f;
    s2 = g_ui_scale_x * 0.025390625f;
    count = *(s32 *)(D_001F4A90 + 0x1E00);
    if (count < 0xA0) {
        *(s32 *)(D_001F4A90 + 0x1E00) = count + 1;
        p = (struct Particle *)(D_001F4A90 + count * 0x30);
        p->pos_x = pX;
        p->pos_y = pY;
        p->pos_z = pZ;
        p->pos_w = pW;
        p->color1 = 0x0E000000 |
                    (((s32)(clamp1(c_r) * 255.0f) & 0xFF) << 16) |
                    (((s32)(clamp1(c2_b) * 255.0f) & 0xFF) << 8) |
                    ((s32)(clamp1(c2_g) * 255.0f) & 0xFF);
        p->color2 = ((s32)(clamp1(c_g) * 255.0f) << 25) |
                    (((s32)(clamp1(c_b) * 255.0f) & 0xFF) << 16) |
                    (((s32)(clamp1(c_a) * 255.0f) & 0xFF) << 8) |
                    ((s32)(clamp1(c2_r) * 255.0f) & 0xFF);
        p->scale_x = s1;
        p->scale_y = s2;
        p->rot = 0.1f;
        p->pad24 = 0;
        p->mode = 3;
        p->pad26 = 0;
    }

    /* Adjust position 2 */
    pX += osc * 0.06f * cosf(timeStep * 1.5707964f);
    pY += osc * 0.06f * sinf(timeStep * 1.5707964f);

    /* Particle 8 */
    s1 = g_ui_scale_x * 0.01953125f;
    count = *(s32 *)(D_001F4A90 + 0x1E00);
    if (count < 0xA0) {
        *(s32 *)(D_001F4A90 + 0x1E00) = count + 1;
        p = (struct Particle *)(D_001F4A90 + count * 0x30);
        p->pos_x = pX;
        p->pos_y = pY;
        p->pos_z = pZ;
        p->pos_w = pW;
        p->color1 = 0x0E000000 |
                    (((s32)(clamp1(c_r) * 255.0f) & 0xFF) << 16) |
                    (((s32)(clamp1(c2_b) * 255.0f) & 0xFF) << 8) |
                    ((s32)(clamp1(c2_g) * 255.0f) & 0xFF);
        p->color2 = 0x0E000000 |
                    (((s32)(clamp1(c_r) * 255.0f) & 0xFF) << 16) |
                    (((s32)(clamp1(c2_b) * 255.0f) & 0xFF) << 8) |
                    ((s32)(clamp1(c2_g) * 255.0f) & 0xFF);
        p->scale_x = s1;
        p->scale_y = 0.0f;
        p->rot = 0.1f;
        p->pad24 = 0;
        p->mode = 3;
        p->pad26 = 0;
    }

    /* Adjust position 3 */
    pX += osc * 0.05f * cosf(timeStep * 1.5707964f);
    pY += osc * 0.05f * sinf(timeStep * 1.5707964f);

    /* Particle 9 */
    s1 = g_ui_scale_x * 0.0234375f;
    s2 = g_ui_scale_x * 0.01953125f;
    count = *(s32 *)(D_001F4A90 + 0x1E00);
    if (count < 0xA0) {
        *(s32 *)(D_001F4A90 + 0x1E00) = count + 1;
        p = (struct Particle *)(D_001F4A90 + count * 0x30);
        p->pos_x = pX;
        p->pos_y = pY;
        p->pos_z = pZ;
        p->pos_w = pW;
        p->color1 = ((s32)(clamp1(c_g) * 255.0f) << 25) |
                    (((s32)(clamp1(c_b) * 255.0f) & 0xFF) << 16) |
                    (((s32)(clamp1(c_a) * 255.0f) & 0xFF) << 8) |
                    ((s32)(clamp1(c2_r) * 255.0f) & 0xFF);
        p->color2 = 0x0E000000 |
                    (((s32)(clamp1(c_r) * 255.0f) & 0xFF) << 16) |
                    (((s32)(clamp1(c2_b) * 255.0f) & 0xFF) << 8) |
                    ((s32)(clamp1(c2_g) * 255.0f) & 0xFF);
        p->scale_x = s1;
        p->scale_y = s2;
        p->rot = 0.1f;
        p->pad24 = 0;
        p->mode = 3;
        p->pad26 = 0;
    }

    /* Particle 10 */
    s1 = g_ui_scale_x * 0.015625f;
    s2 = g_ui_scale_x * 0.01953125f;
    count = *(s32 *)(D_001F4A90 + 0x1E00);
    if (count < 0xA0) {
        *(s32 *)(D_001F4A90 + 0x1E00) = count + 1;
        p = (struct Particle *)(D_001F4A90 + count * 0x30);
        p->pos_x = pX;
        p->pos_y = pY;
        p->pos_z = pZ;
        p->pos_w = pW;
        p->color1 = 0x0E000000 |
                    (((s32)(clamp1(c_r) * 255.0f) & 0xFF) << 16) |
                    (((s32)(clamp1(c2_b) * 255.0f) & 0xFF) << 8) |
                    ((s32)(clamp1(c2_g) * 255.0f) & 0xFF);
        p->color2 = ((s32)(clamp1(c_g) * 255.0f) << 25) |
                    (((s32)(clamp1(c_b) * 255.0f) & 0xFF) << 16) |
                    (((s32)(clamp1(c_a) * 255.0f) & 0xFF) << 8) |
                    ((s32)(clamp1(c2_r) * 255.0f) & 0xFF);
        p->scale_x = s2;
        p->scale_y = s1;
        p->rot = 0.1f;
        p->pad24 = 0;
        p->mode = 3;
        p->pad26 = 0;
    }

    particle_sys_render(NULL);
    *(s32 *)(D_001F4A90 + 0x1E00) = 0;
}
