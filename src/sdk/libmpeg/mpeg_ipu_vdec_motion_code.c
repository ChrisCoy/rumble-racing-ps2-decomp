/* @orig func_00103ED0 0x00103ED0 */
#include "ps2types.h"

extern s16 _ipuVdec(s32 arg0);

/*
 * Calls func_001050A0 with constant argument 3 and returns its result.
 */
s16 mpeg_ipu_vdec_motion_code(void) {
    return _ipuVdec(3);
}
