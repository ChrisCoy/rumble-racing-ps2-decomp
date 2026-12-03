/* @orig func_00103EF0 0x00103EF0 */
#include "ps2types.h"

extern s32 D_001DB7AC;
extern s32 D_001DB7B0;

/*
 * func_00103EF0 (_dualPrimeVector)
 *
 * Computes offset/interpolated vectors based on mode variables D_001DB7AC and D_001DB7B0.
 * Operates on integer coordinates with ceiling-like rounding (x > 0 ? (x + 1) / 2 : x / 2).
 */
void _dualPrimeVector(s32 *out, const s32 *base, s32 stepX, s32 stepY) {
    if (D_001DB7AC == 3) {
        if (D_001DB7B0 != 0) {
            s32 halfX = (stepX > 0) ? ((stepX + 1) >> 1) : (stepX >> 1);
            out[0] = base[0] + halfX;

            s32 halfY = (stepY > 0) ? ((stepY + 1) >> 1) : (stepY >> 1);
            out[1] = base[1] + halfY - 1;

            s32 tripleX = stepX * 3;
            if (stepX > 0) {
                tripleX++;
            }
            out[2] = base[0] + (tripleX >> 1);

            s32 tripleY = stepY * 3;
            if (stepY > 0) {
                tripleY++;
            }
            out[3] = base[1] + (tripleY >> 1) + 1;
        } else {
            s32 tripleX = stepX * 3;
            if (stepX > 0) {
                tripleX++;
            }
            out[0] = base[0] + (tripleX >> 1);

            s32 tripleY = stepY * 3;
            if (stepY > 0) {
                tripleY++;
            }
            out[1] = base[1] + (tripleY >> 1) - 1;

            s32 halfX = (stepX > 0) ? ((stepX + 1) >> 1) : (stepX >> 1);
            out[2] = base[0] + halfX;

            s32 halfY = (stepY > 0) ? ((stepY + 1) >> 1) : (stepY >> 1);
            out[3] = base[1] + halfY + 1;
        }
    } else {
        s32 halfX = (stepX > 0) ? ((stepX + 1) >> 1) : (stepX >> 1);
        out[0] = base[0] + halfX;

        s32 halfY = (stepY > 0) ? ((stepY + 1) >> 1) : (stepY >> 1);
        s32 valY = base[1] + halfY;
        out[1] = valY;

        if (D_001DB7AC == 1) {
            out[1] = valY - 1;
        } else {
            out[1] = valY + 1;
        }
    }
}
