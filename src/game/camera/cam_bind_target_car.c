#include "ps2types.h"

struct CamTargetSlot {
    void *car;
    void *physics_obj;
    void *mat_a0;
    void *mat_60;
    void *mat_80;
};

extern struct CamTargetSlot D_000005B0[];

/*
 * cam_bind_target_car (@orig func_0015BF30)
 *
 * Binds a car actor's transform/physics pointers into camera target slot
 * `slot_idx` (D_000005B0), or clears the slot when `car == NULL`.
 */
void cam_bind_target_car(s32 slot_idx, u8 *car)
{
    struct CamTargetSlot *slot = &D_000005B0[slot_idx];

    if (car != NULL) {
        u8 *phys = *(u8 **)(car + 0xa8);
        u8 *xform = *(u8 **)(phys + 0xc);

        slot->mat_a0 = xform + 0xa0;
        slot->mat_60 = xform + 0x60;
        slot->mat_80 = xform + 0x80;
        slot->physics_obj = phys;
        slot->car = car;
    } else {
        slot->mat_a0 = NULL;
        slot->mat_60 = NULL;
        slot->mat_80 = NULL;
        slot->physics_obj = NULL;
        slot->car = NULL;
    }
}
