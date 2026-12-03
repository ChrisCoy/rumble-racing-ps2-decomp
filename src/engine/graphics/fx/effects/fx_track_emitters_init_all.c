/* @orig func_0012F4C0 0x0012F4C0 */
#include "ps2types.h"

struct FxTrackEmitter {
    u32 unk0;
    u32 flags;
    u8 pad[0x78];
};

extern s32 D_001EA2F4;
extern struct FxTrackEmitter D_001E0420[];
extern void fx_init_track_lighting(void); /* func_0012ECF0 */
extern void fx_emitter_init_color_ramp(struct FxTrackEmitter *emitter); /* func_0012F310 */

/**
 * Initializes track lighting and all uninitialized track FX emitter color ramps
 * in D_001E0420 (count D_001EA2F4) whose initialized bit 31 is not yet set.
 *
 * @orig func_0012F4C0
 */
void fx_track_emitters_init_all(void)
{
    s32 i;

    fx_init_track_lighting();
    for (i = 0; i < D_001EA2F4; i++) {
        if ((D_001E0420[i].flags & 0x80000000) == 0) {
            fx_emitter_init_color_ramp(&D_001E0420[i]);
        }
    }
}
