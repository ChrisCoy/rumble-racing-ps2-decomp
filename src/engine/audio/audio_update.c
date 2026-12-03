/* @orig func_001AB5F0 0x001AB5F0 */
#include "ps2types.h"

/* Callee declarations */
extern s32 audio_iop_music_ring_free_slots(void); /* func_001B68C0 */
extern void stream_update(void); /* func_001263D0 */
extern void audio_pump_speech_stream(void); /* func_001AB720 */
extern void audio_poll_iop_reply(void); /* func_001AB860 */
extern void audio_submit_cmd_buffer(void); /* func_001ABA00 */
extern void audio_play_2d_sfx(u32 id, s32 param); /* func_001AC190 */
extern void audio_play_3d_sfx(u32 id, void *ptr, f32 f1, f32 f2); /* func_001AC1C0 */
extern void audio_submit_music_chunk(void); /* func_001AC770 */
extern void audio_cmd_speech_pos(s32 arg0); /* func_001AC910 */
extern void audio_speech_stop(void); /* func_001ACA20 */
extern void audio_update_car_engines(void); /* func_001ACC30 */
extern void audio_update_car_telemetry(void); /* func_001AD080 */

/* Global variables referenced relative to $gp */
extern s32 D_001F31C0;  /* 0x1ad0($gp) */
extern s32 D_001F21D8;  /* 0x0ae8($gp) */
extern f32 D_001F20EC;  /* 0x09fc($gp) */
extern u8 D_001F20E0[]; /* 0x09f0($gp) */
extern s32 D_001F36D4;  /* 0x1fe4($gp) */
extern u8 D_001F21BE;   /* 0x0ace($gp) */
extern s32 D_001F3618;  /* 0x1f28($gp) */
extern u8 *D_001F3610;  /* 0x1f20($gp) */
extern s32 D_001F3614;  /* 0x1f24($gp) */

/*
 * func_001AB5F0:
 * Subsystem update routine handling audio/event triggers, state resets,
 * and calling various frame update/notification routines.
 */
void audio_update(void) {
    if (D_001F31C0 != 0) {
        if (D_001F21D8 > 0) {
            if (D_001F20EC == 0.0f) {
                audio_play_2d_sfx((u16)D_001F21D8, -1);
            } else {
                audio_play_3d_sfx((u16)D_001F21D8, D_001F20E0, 4.0f, 1.0f);
            }
        }
        D_001F21D8 = 0;

        audio_poll_iop_reply();
        stream_update();

        if (D_001F36D4 != 0 && audio_iop_music_ring_free_slots() != 0) {
            audio_submit_music_chunk();
        }

        audio_pump_speech_stream();

        if (D_001F21BE != 0) {
            audio_update_car_telemetry();
        } else {
            audio_update_car_engines();
        }

        if (D_001F3618 != -1) {
            if (*(s32 *)(D_001F3610 + 0xb0) == D_001F3614) {
                audio_cmd_speech_pos(0x15);
            } else {
                audio_speech_stop();
            }
        }

        audio_submit_cmd_buffer();
    }
}
