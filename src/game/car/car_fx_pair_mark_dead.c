#include "ps2types.h"

#define FX_EMITTER_FLAG_DETACH 0x20000000U

typedef struct {
    u8 pad0[0xc];
    u32 flags;
} FxEmitterHead;

typedef struct {
    FxEmitterHead *tire_em;
    FxEmitterHead *trail_em;
} CarFxPair;

/*
 * car_fx_pair_mark_dead (@orig func_001448E0)
 *
 * Marks both non-NULL emitters in a car exhaust/wheel FX pair for teardown
 * by setting bit 0x20000000 in each emitter's flags (+0x0C).
 */
void car_fx_pair_mark_dead(CarFxPair *pair)
{
    FxEmitterHead *em;

    em = pair->tire_em;
    if (em != NULL) {
        em->flags |= FX_EMITTER_FLAG_DETACH;
    }

    em = pair->trail_em;
    if (em != NULL) {
        em->flags |= FX_EMITTER_FLAG_DETACH;
    }
}
