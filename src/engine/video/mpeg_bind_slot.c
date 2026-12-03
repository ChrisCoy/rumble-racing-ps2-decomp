/* @orig func_001B86E0 0x001B86E0 */
#include "ps2types.h"

extern s32 *D_001ED11C; /* 8-slot MPEG player table */
extern u8 D_001DD86C[]; /* player->bound_slot offset */

/* Binds MPEG player to stream slot `slot`, clearing any previous occupant's back-link. */
void mpeg_bind_slot(s32 slot, s32 player) {
    s32 old = D_001ED11C[slot];
    if (old != 0) {
        *(s32 *)(D_001DD86C + old) = -1;
    }
    D_001ED11C[slot] = player;
    if (player != 0) {
        *(s32 *)(D_001DD86C + player) = slot;
    }
}
