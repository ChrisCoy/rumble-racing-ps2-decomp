/* @orig func_00104BD0 0x00104BD0 */
#include "ps2types.h"

void mpeg_decode_motion_delta(s32 *pmv, s32 r_size, s32 code, s32 residual, s32 full_pel)
{
    s32 lim = 16 << r_size;
    s32 mv = *pmv;
    if (full_pel != 0) {
        mv >>= 1;
    }
    if (code > 0) {
        mv = mv + 1 + ((code - 1) << r_size) + residual;
        if (mv >= lim) {
            mv -= (lim << 1);
        }
    } else if (code < 0) {
        mv = mv - 1 - ((~code) << r_size) - residual;
        if (mv < -lim) {
            mv += (lim << 1);
        }
    }
    *pmv = (full_pel != 0) ? (mv << 1) : mv;
}
