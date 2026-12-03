#include "ps2types.h"

typedef struct CamBank {
    u32 slots[11];    /* +0x00: CamCtrl * pointers */
    u32 active_slot;  /* +0x2C */
} CamBank;

extern u32     D_000004D8[]; /* per-player replay-cam flag ($gp+0x4D8) */
extern CamBank D_000004F0[]; /* replay camera bank ($gp+0x4F0) */
extern CamBank D_00000550[]; /* gameplay camera bank ($gp+0x550) */

/* Returns the active CamCtrl pointer for `player` (from replay or gameplay bank). */
u32 cam_director_get_active(s32 player)
{
    if (D_000004D8[player] != 0) {
        CamBank *bank = &D_000004F0[player];
        return bank->slots[bank->active_slot];
    } else {
        CamBank *bank = &D_00000550[player];
        return bank->slots[bank->active_slot];
    }
}
