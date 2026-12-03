#include "ps2types.h"

extern s16 D_001ECE14[]; /* per-car audio pitch scale table */

/* Clamps `value` to [0, 0x10000] and stores its low 16 bits into D_001ECE14[index]. */
void audio_set_car_pitch_scale(s32 index, s32 value)
{
    if (value < 0) {
        value = 0;
    } else if (value > 0x10000) {
        value = 0x10000;
    }
    D_001ECE14[index] = (s16)value;
}
