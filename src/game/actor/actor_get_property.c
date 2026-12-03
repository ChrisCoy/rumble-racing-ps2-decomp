/* @orig func_0016CF00 0x0016CF00 */
#include "ps2types.h"

/* Racer object fields used by the property query below. */
struct RacerShape {
    u8  pad[0x60];
    f32 radius;                 /* 0x60 */
};

struct Racer {
    u8  pad00[0x40];
    f32 pos[4];                 /* 0x40 x,y,z,(w)  (lqc2 operand, 16-byte aligned) */
    u8  pad50[0x30];
    struct RacerShape *shape;   /* 0x80 */
    u8  pad84[0x40];
    s16 field_c4;               /* 0xC4 */
    u8  state;                  /* 0xC6 */
    u8  field_c7;               /* 0xC7 */
    u8  field_c8;               /* 0xC8 */
    u8  padc9[0x0F];
    f32 field_d8;               /* 0xD8 */
    u8  paddc[0x14];
    s8  field_f0;               /* 0xF0 */
    u8  padf1;
    s16 field_f2;               /* 0xF2 */
    u8  padf4[0x18];
    void *field_10c;            /* 0x10C */
};

/**
 * actor_get_property - return integer property `prop` (0..10) of an actor (called by actor_base_dispatch op 9).
 *
 * Returns integer property `prop` (0..10) of a racer/actor; 0 for out-of-range props
 * (jump table at 0x001E8400).  Case 5 returns the smallest surface gap between
 * this racer and the two racers listed at gp+0xBB0 (0x001F22A0), clamped to >= 0;
 * the original computes the distance with VU0 macro ops (lqc2/vsub.xyz/vmul.xyz/
 * vaddy.x/vaddz.x + sqrt.s), written here as the equivalent float math.
 */
s32 actor_get_property(struct Racer *racer, u32 prop)
{
    switch (prop) {
    case 0:
        return racer->field_c4;
    case 1:
        return (s32)racer->pos[0];
    case 2:
        return (s32)racer->pos[1];
    case 3:
        return (s32)racer->pos[2];
    case 4:
        return (s32)racer->field_d8;
    case 5: {
        struct Racer **racers = (struct Racer **)(ps2_gp + 0xBB0);
        f32 best = 65536.0f;
        s32 i;

        for (i = 0; i < 2; i++) {
            struct Racer *other = racers[i];
            f32 dx = other->pos[0] - racer->pos[0];
            f32 dy = other->pos[1] - racer->pos[1];
            f32 dz = other->pos[2] - racer->pos[2];
            f32 gap = sqrtf(dx * dx + dy * dy + dz * dz)
                    - (racer->shape->radius + other->shape->radius);

            if (gap < best) {
                best = gap;
            }
        }
        i = (s32)best;
        return (i < 0) ? 0 : i;
    }
    case 6:
        return racer->state;
    case 7:
        return racer->field_c7;
    case 8:
        return racer->field_c8;
    case 9:
        if (racer->state == 1 || racer->state == 7) {
            return racer->field_f2 + 1;
        }
        break;
    case 10:
        if ((racer->state == 1 || racer->state == 7) && racer->field_10c != NULL) {
            return racer->field_f0 + 1;
        }
        break;
    }
    return 0;
}
