/* @orig func_00104DD8 0x00104DD8 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern u32 mpeg_ipu_vdec_motion_code(void);
extern void mpeg_decode_motion_delta(void *p0, s32 p1, u32 p2, u32 p3, s32 p4);
extern u32 _ipuVdec(s32 count);
extern u32 _nextBit(s32 param);

/*
 * func_00104DD8: _motionVector
 * Calculates or updates motion vectors across two components (e.g. X and Y),
 * invoking helper setup routines, scaling component 1 if requested, and
 * optionally storing output values via func_00103ED0.
 */
void _motionVector(s32 *vec, u32 *out, s32 param3, s32 param4, s32 flag1, s32 flag2, s32 extra) {
    u32 temp;
    u32 subResult;

    temp = _ipuVdec(2);
    if (param3 != 0 && temp != 0) {
        subResult = _nextBit(param3);
    } else {
        subResult = 0;
    }

    mpeg_decode_motion_delta(vec, param3, temp, subResult, extra);

    if (flag1 != 0) {
        *out = mpeg_ipu_vdec_motion_code();
    }

    temp = _ipuVdec(2);
    if (param4 != 0 && temp != 0) {
        subResult = _nextBit(param4);
    } else {
        subResult = 0;
    }

    if (flag2 != 0) {
        vec[1] >>= 1;
    }

    mpeg_decode_motion_delta(&vec[1], param4, temp, subResult, extra);

    if (flag2 != 0) {
        vec[1] <<= 1;
    }

    if (flag1 != 0) {
        out[1] = mpeg_ipu_vdec_motion_code();
    }
}
