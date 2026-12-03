/* @orig func_001AD6D0 0x001AD6D0 */
#include "ps2types.h"

/* Extern functions */
extern u8 *audio_cmd_alloc(s32 arg0);
extern void audio_engine_slots_reset(void);
extern void audio_3d_pool_init(void);
extern void audio_flush(void);

/* Extern globals (resolved at link time by address) */
extern u16 D_001ECE16;
extern u32 D_001F31CC;
extern u32 D_001F31D0;
extern u16 D_001ECE14;
extern u32 D_001F31C4;
extern u32 D_001F21D8;
extern u8  D_002288B0;
extern u8  D_002288B1;
extern u8  D_001F2170;
extern u8  D_00228722;
extern u8  D_0022871A;
extern u8  D_001F36C2;
extern u32 D_001F31C8;
extern u8  D_001EAC80[];
extern u8  D_001F2171[];
extern u8  D_001F3641;
extern u32 D_001F31C0;

/*
 * func_001AD6D0
 *
 * Initializes sound/game configuration buffers and state.
 * Takes a flag indicating mode (0 for normal loaded config, non-zero for default/fallback).
 */
void audio_race_init(s32 mode) {
    u8 *buf;
    u8 val;
    s32 i;
    u8 *dst;
    u8 *src;

    buf = audio_cmd_alloc(0x10);

    D_001ECE16 = 0;
    D_001F31CC = 0;
    D_001F31D0 = 0;
    D_001ECE14 = 0;
    D_001F31C4 = 0;
    D_001F21D8 = 0;

    audio_engine_slots_reset();
    if (buf != NULL) {
        if (mode != 0) {
            buf[1] = 7;
            buf[2] = 1;
            buf[3] = 2;
            buf[4] = 0;
            buf[5] = 0;
            D_001F36C2 = 0;
        } else {
            buf[1] = D_002288B0;
            buf[2] = D_002288B1;
            buf[3] = D_001F2170;
            if (D_00228722 != 0) {
                val = 1;
            } else {
                val = D_0022871A;
            }
            buf[4] = val;
            buf[5] = 0;
            D_001F36C2 = buf[4];
        }

        dst = &buf[6];
        src = D_001F2171;
        D_001F31C8 = 0;

        for (i = 0; i < (s32)buf[3]; i++) {
            if (mode != 0) {
                dst[0] = 0;
            } else {
                dst[0] = D_001EAC80[(u32)src[1] * 28 + 0xA];
            }

            if (mode != 0) {
                dst[1] = (u8)i;
            } else {
                dst[1] = (u8)(s8)src[0];
            }

            dst[2] = 0;
            dst += 4;
            src += 8;
        }

        D_001F3641 = 0;
    }

    audio_3d_pool_init();
    audio_flush();
    D_001F31C0 = 1;
}
