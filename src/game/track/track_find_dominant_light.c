/* @orig func_0015FC10 0x0015FC10 */
#include "ps2types.h"

extern s32 D_001F1EB0;
extern u8 *D_001F1EBC;
extern f32 D_001F1EE0;
extern u32 D_001F1EF0[4];

/**
 * Scans the track light entries in D_001F1EBC (+0x18, stride 0x40, count at +0x11)
 * to find the light with the highest intensity (+0x30), storing its intensity in
 * D_001F1EE0 and its 4-word vector (+0x20) in D_001F1EF0.
 *
 * @orig func_0015FC10
 */
void track_find_dominant_light(void)
{
    u8 *track_lights;
    u8 *entry;
    s32 count, i;

    if (D_001F1EB0 == 0) {
        return;
    }
    track_lights = D_001F1EBC;
    entry = *(u8 **)(track_lights + 0x18);
    count = (s32)track_lights[0x11];
    D_001F1EE0 = 0.0f;
    for (i = 0; i < count; i++, entry += 0x40) {
        f32 intensity = *(f32 *)(entry + 0x30);
        if (!(intensity <= D_001F1EE0)) {
            const u32 *vec = (const u32 *)(entry + 0x20);
            D_001F1EE0 = intensity;
            D_001F1EF0[0] = vec[0];
            D_001F1EF0[1] = vec[1];
            D_001F1EF0[2] = vec[2];
            D_001F1EF0[3] = vec[3];
        }
    }
}
