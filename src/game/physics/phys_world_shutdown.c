#include "ps2types.h"

typedef struct PhysWorldShutdownObj {
    u8   pad_00[0x0C];
    void (*on_destroy)(struct PhysWorldShutdownObj *self); /* +0x0C */
} PhysWorldShutdownObj;

extern PhysWorldShutdownObj *D_FFFFF908;

/* Invokes the destroy callback (+0x0C) on D_FFFFF908 if non-NULL, then clears it. */
void phys_world_shutdown(void)
{
    PhysWorldShutdownObj *obj = D_FFFFF908;
    if (obj != 0) {
        obj->on_destroy(obj);
        D_FFFFF908 = 0;
    }
}
