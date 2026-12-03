/* @orig func_001D4440 0x001D4440 */
#include "ps2types.h"

/*
 * Global variables accessed via GP-relative offsets:
 * -0x27f0($gp) -> D_001EEF00
 * -0x27ec($gp) -> D_001EEF04
 * -0x27e8($gp) -> D_001EEF08
 * -0x27d0($gp) -> D_001EEF20
 * -0x27cc($gp) -> D_001EEF24
 * -0x27c8($gp) -> D_001EEF28
 */
extern f32 D_001EEF00;
extern f32 D_001EEF04;
extern f32 D_001EEF08;
extern f32 D_001EEF20;
extern f32 D_001EEF24;
extern f32 D_001EEF28;

struct Context {
    u8 pad[0x48];
    f32 timer;
};

/*
 * Calculates periodic triangle/sawtooth waveform values based on a timer
 * at offset 0x48 and writes them to global animation/rendering variables.
 */
void hud_anim_mgr_update_pulse_colors(struct Context *ctx)
{
    f32 t1;
    f32 val1;
    f32 t2;
    f32 val2;

    /* Waveform 1: period 0.5s (0x3f000000 = 0.5f) */
    t1 = ctx->timer / 0.5f;
    t1 = t1 - (f32)(s32)t1;

    if (t1 < 0.5f) {
        val1 = 0.4f + t1 * 0.6f;
    } else {
        val1 = 0.4f + (1.0f - t1) * 0.6f;
    }

    D_001EEF08 = val1;
    D_001EEF00 = val1;
    D_001EEF04 = 1.0f;

    /* Waveform 2: period 0.4s (0x3eccffcd = 0.4f) */
    t2 = ctx->timer / 0.4f;
    t2 = t2 - (f32)(s32)t2;

    if (t2 < 0.5f) {
        val2 = 0.4f + t2 * 0.6f;
    } else {
        val2 = 0.4f + (1.0f - t2) * 0.6f;
    }

    D_001EEF28 = val2;
    D_001EEF24 = val2;
    D_001EEF20 = 1.0f;
}
