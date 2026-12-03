/* @orig func_00171840 0x00171840 */
#include "ps2types.h"

extern f32 *D_00000954;
extern f32 D_00001010[7];
extern f32 D_00001030[7];

/**
 * Precomputes 7 sin/cos ring samples at pi/6 increments (using the 16384-entry
 * lookup table D_00000954) into D_00001030 (sin) and D_00001010 (cos) for
 * boost/jump tube rendering.
 *
 * @orig func_00171840
 */
void fx_tube_sys_init(void)
{
    f32 angle_step;
    f32 angle;
    f32 rad_to_idx;
    s32 i;

    *(u32 *)&angle_step = 0x3f060a92; /* pi / 6 */
    *(u32 *)&angle = 0;
    *(u32 *)&rad_to_idx = 0x4522f983; /* 16384 / (2 * pi) */

    for (i = 0; i < 7; i++) {
        s32 idx = (s32)(rad_to_idx * angle);
        angle += angle_step;
        D_00001030[i] = D_00000954[idx & 0x3fff];
        D_00001010[i] = D_00000954[(idx + 0x1000) & 0x3fff];
    }
}
