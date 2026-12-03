#include "ps2types.h"

extern void audio_speech_stop(void); /* func_001ACA20 */

extern u8  D_FFFFE2E4; /* abort-in-progress guard ($gp-0x1D1C) */
extern u8  D_FFFFE2D4; /* speech state flags ($gp-0x1D2C = D_001EF9C4) */
extern u32 D_FFFFE2C8; /* ($gp-0x1D38) */
extern u8  D_FFFFE2CC; /* ($gp-0x1D34) */

/* One-shot speech stream abort: stops IOP speech playback and marks state done (0x08). */
void stream_speech_abort(void)
{
    if (D_FFFFE2E4 == 0) {
        D_FFFFE2E4 = 1;
        audio_speech_stop();
        D_FFFFE2C8 = 0;
        D_FFFFE2CC = 0;
        D_FFFFE2D4 &= 0xDF;
        D_FFFFE2D4 |= 0x08;
    }
}
