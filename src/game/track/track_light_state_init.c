#include "ps2types.h"

/*
 * track_light_state_init (@orig func_00160840)
 *
 * Initializes an actor's per-object track light state block: sets ambient/
 * diffuse w components (+0x3C, +0x7C) to 1.0f and clears active flags.
 */
void track_light_state_init(u8 *light_state)
{
    *(u32 *)(light_state + 0x30) = 0;
    *(u32 *)(light_state + 0x34) = 0;
    *(u32 *)(light_state + 0x38) = 0;
    *(u32 *)(light_state + 0x3c) = 0x3f800000u;
    *(u32 *)(light_state + 0x7c) = 0x3f800000u;
    *(u8 *)(light_state + 0x91) = 0;
    *(u8 *)(light_state + 0x93) = 0;
}
