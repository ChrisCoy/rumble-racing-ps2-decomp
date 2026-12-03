/* @orig func_001043D8 0x001043D8 */
#include "ps2types.h"

// Forward declarations of callees
extern s32 _sliceA0(s32 count, s32 *p_idx, s32 *p_rem, void *sp);
extern s32 _waitBdecOut(void);
extern s32 _peepBit(s32 arg0);
extern s32 _mbAddressIncrement(void);
extern void _Error(const char *msg);
extern s32 _decMB0(s32 *p_a0, s32 *p_a1, void *p_a2, void *sp, void *s1, void *s0);
extern s32 _skipMB0(void *sp, s32 *p_a1, void *s1, s32 *p_a3);
extern s32 _motionComp0(s32 idx, s32 rem, s32 v1, s32 v2, void *sp, void *s1, void *s0);
extern void _doMC(s32 toggle);

// Global data definitions
// 0x1E0000 - 0x48F8 = 0x001DB708
extern s32 D_001DB708;
// 0x1E0000 - 0x4408 = 0x001DBBF8; + 0x280 = 0x001DBE78
// Base address for indexed array access: 0x001DBBF8 + 0x13C = 0x001DBD34
extern s32 D_001DBE78;
extern u8 D_001DBD34[];

/*
 * func_001043D8 (_slice0):
 * Slices/processes elements up to count (param_2).
 * Initializes tracking counters and iterates through items, toggling state
 * and dispatching to slicing/processing subroutines.
 */
s32 _slice0(s32 unused, s32 count) {
    u8 buf_sp[0x20];
    u8 buf_s1[0x10];
    u8 buf_s0[0x10];
    s32 cur_idx;
    s32 rem_count;
    s32 val48;
    s32 val4C;
    s32 val50;
    s32 ret;

    cur_idx = 0;
    rem_count = 0;

    ret = _sliceA0(count, &cur_idx, &rem_count, buf_sp);
    if (ret != 0) {
        return ret;
    }

    D_001DB708 = 0;

    while (cur_idx < count) {
        *(s32 *)&D_001DBD34[D_001DBE78 * 0x140] = 0;

        ret = _waitBdecOut();
        if (ret == 0) {
            return 2;
        }

        if (rem_count == 0) {
            ret = _peepBit(0x17);
            if (ret == 0 || D_001DB708 != 0) {
                D_001DB708 = 0;
                return 3;
            }
            rem_count = _mbAddressIncrement();
            if (D_001DB708 != 0) {
                D_001DB708 = 0;
                return 1;
            }
        }

        if (cur_idx >= count) {
            _Error((const char *)0x001E6010);
            return 2;
        }

        if (rem_count == 1) {
            ret = _decMB0(&val48, &val4C, &val50, buf_sp, buf_s1, buf_s0);
            if (ret == 0) {
                D_001DB708 = 0;
                return 1;
            }
        } else {
            ret = _skipMB0(buf_sp, &val4C, buf_s1, &val48);
            if (ret == 0) {
                D_001DB708 = 0;
                return 2;
            }
        }

        ret = _motionComp0(cur_idx, rem_count, val48, val4C, buf_sp, buf_s1, buf_s0);
        if (ret == 0) {
            D_001DB708 = 0;
            return 2;
        }

        if (cur_idx != 0) {
            _doMC(D_001DBE78 ^ 1);
        }

        cur_idx++;
        rem_count--;
        D_001DBE78 ^= 1;
    }

    return 0;
}
