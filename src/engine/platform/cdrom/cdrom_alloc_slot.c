#include "ps2types.h"

typedef struct CdromSlot {
    u8 pad_00[0x20];
    u8 in_use;
    u8 pad_21[0x03];
} CdromSlot;

extern CdromSlot D_001EEFB0[]; /* 4 x 0x24-byte CD file slots */

/* Finds the first unused CD-ROM file slot (0..3), or returns -1 if all are in use. */
s32 cdrom_alloc_slot(void)
{
    CdromSlot *slot = D_001EEFB0;
    s32 i;

    for (i = 0; i < 4; i++) {
        if (slot->in_use == 0) {
            return i;
        }
        slot++;
    }
    return -1;
}
