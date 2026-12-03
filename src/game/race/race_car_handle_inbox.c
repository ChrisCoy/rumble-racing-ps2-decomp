/* @orig func_00174C30 0x00174C30 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern void actor_inbox_remove(void *param_1, s32 index);

/*
 * Global variables
 */
#define D_001050 ((u8 *)GP32(0x1050))

struct ItemData {
    u8 pad[0x18];
    u16 flags;
};

struct Entry {
    u8 type;
    u8 id;
};

struct Container {
    u8 pad[0xb8];
    struct Entry entries[4];
};

/*
 * func_00174C30:
 * Iterates up to 4 entry elements (each 2 bytes: type and id) at offset 0xb8.
 * If type is 0, execution stops early.
 * If type is 0x15 or 0x14, updates bit 0 of the corresponding item's flag field
 * (set for 0x15, clear for 0x14) and calls func_0016C9F0(container, i).
 * Otherwise advances to the next entry.
 */
void race_car_handle_inbox(struct Container *container) {
    s32 i;

    for (i = 0; i < 4; ) {
        u8 type = container->entries[i].type;

        if (type == 0) {
            return;
        }

        if (type == 0x15 || type == 0x14) {
            u8 id = container->entries[i].id;
            struct ItemData *item = (struct ItemData *)(D_001050 + ((u32)id << 5));

            if (type == 0x15) {
                item->flags |= 1;
            } else {
                item->flags &= ~1;
            }

            actor_inbox_remove(container, i);
        } else {
            i++;
        }
    }
}
