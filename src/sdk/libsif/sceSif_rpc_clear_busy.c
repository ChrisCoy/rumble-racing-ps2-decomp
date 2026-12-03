/* @orig func_0010BFF0 0x0010BFF0 */
#include "ps2types.h"

typedef struct {
    u8 pad00[0x10];
    u32 flags;
    u8 pad14[0x04];
    u32 state;
} Obj_0010BFF0;

/* Clears bit 0 of flags and resets state to 0. */
void sceSif_rpc_clear_busy(Obj_0010BFF0 *obj) {
    u32 flags = obj->flags;
    obj->state = 0;
    obj->flags = flags & ~1u;
}
