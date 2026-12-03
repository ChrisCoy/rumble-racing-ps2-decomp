/* @orig func_00104C58 0x00104C58 */
#include "ps2types.h"

/* Callee prototypes */
extern u32 _nextBit(s32);
extern void _motionVector(void *, u32, u32, u32, s32, s32, s32);

/*
 * func_00104C58 (_motionVectors)
 *
 * Updates motion vector buffers/state based on mode flags.
 * If mode != 1, allocates/initializes two motion vector slots and updates both.
 * If mode == 1, conditionally updates slot state and copies the vector.
 */
void _motionVectors(u8 *baseVectors, u32 arg1, u32 *stateArray, s32 index,
                   s32 mode, s32 flag1, u32 arg6, u32 arg7, s32 flag2, s32 arg9) {
    u32 val;
    u32 *vec;

    if (mode != 1) {
        val = _nextBit(1);
        stateArray[index] = val;
        _motionVector(&baseVectors[index * 8], arg1, arg6, arg7, flag2, arg9, 0);

        val = _nextBit(1);
        stateArray[index + 2] = val;
        _motionVector(&baseVectors[index * 8 + 16], arg1, arg6, arg7, flag2, arg9, 0);
        return;
    }

    if (flag1 == 0 && flag2 == 0) {
        val = _nextBit(1);
        stateArray[index + 2] = val;
        stateArray[index] = val;
    }

    vec = (u32 *)&baseVectors[index * 8];
    _motionVector(vec, arg1, arg6, arg7, flag2, arg9, 0);
    vec[4] = vec[0];
    vec[5] = vec[1];
}
