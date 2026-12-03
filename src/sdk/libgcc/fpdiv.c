/* @orig func_0011FC98 0x0011FC98 */
#include "ps2types.h"

/* Decompiled fpdiv (software floating point division / unpack-divide-pack) */

struct FloatRep {
    u32 type;       /* 0x00: 0/1 = special/denorm/zero, 2 = inf, 3 = normal, 4 = NaN/zero? */
    u32 sign;       /* 0x04 */
    s32 exp;        /* 0x08 */
    u32 mant;       /* 0x0C */
};

extern f32 __pack_f(struct FloatRep *rep);
extern void __unpack_f(f32 *val, struct FloatRep *out);

f32 fpdiv(f32 a, f32 b) {
    f32 valA;
    f32 valB;
    struct FloatRep repA;
    struct FloatRep repB;
    struct FloatRep *outRep;
    u32 mantA;
    u32 mantB;
    u32 bit;
    u32 quot;

    valA = a;
    valB = b;

    __unpack_f(&valA, &repA);
    __unpack_f(&valB, &repB);

    outRep = &repA;

    if (repA.type < 2) {
        return __pack_f(&repA);
    }

    if (repB.type < 2) {
        return __pack_f(&repB);
    }

    repA.sign ^= repB.sign;

    if (repA.type == 4 || repA.type == 2) {
        if (repA.type == repB.type) {
            return __pack_f((struct FloatRep *)0x001FD098);
        }
        return __pack_f(&repA);
    }

    if (repB.type == 4) {
        repA.mant = 0;
        repA.exp = 0;
        return __pack_f(&repA);
    }

    if (repB.type == 2) {
        repA.type = 4;
        return __pack_f(&repA);
    }

    repA.exp -= repB.exp;
    mantA = repA.mant;
    mantB = repB.mant;

    if (mantA < mantB) {
        repA.exp--;
        mantA <<= 1;
    }

    bit = 0x40000000;
    quot = 0;

    do {
        if (mantA >= mantB) {
            quot |= bit;
            mantA -= mantB;
        }
        bit >>= 1;
        mantA <<= 1;
    } while (bit != 0);

    if ((quot & 0x7F) == 0x40) {
        if ((quot & 0x80) != 0 || mantA != 0) {
            quot += 0x40;
        }
    }

    repA.mant = quot;
    return __pack_f(outRep);
}
