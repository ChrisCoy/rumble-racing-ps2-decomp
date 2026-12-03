#include "ps2types.h"

typedef struct PhysWorldResetObj {
    u32  unk_00;
    void (*on_reset)(struct PhysWorldResetObj *self); /* +0x04 */
} PhysWorldResetObj;

extern PhysWorldResetObj *D_fffff908;

/* Invokes the reset callback (+0x04) on the active physics world (D_fffff908) if set. */
void phys_world_reset(void)
{
    PhysWorldResetObj *obj = D_fffff908;
    if (obj != NULL && obj->on_reset != NULL) {
        obj->on_reset(obj);
    }
}
