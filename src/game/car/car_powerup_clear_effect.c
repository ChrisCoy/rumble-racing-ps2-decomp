#include "ps2types.h"

struct CarPowerupEffect {
    s8 type;
    u8 pad[3];
    u32 timer;
};

struct CarPowerupState {
    u8 pad[0x138];
    struct CarPowerupEffect effects[4];
};

/*
 * car_powerup_clear_effect (@orig func_0017F2E0)
 *
 * Zeroes the timer of any of the 4 active powerup effect slots whose type
 * matches `effect_type`.
 */
void car_powerup_clear_effect(struct CarPowerupState *car, s32 effect_type)
{
    s32 i = 0;
    do {
        if (car->effects[0].type == effect_type) {
            car->effects[0].timer = 0;
        }
        i++;
        car = (struct CarPowerupState *)((u8 *)car + sizeof(struct CarPowerupEffect));
    } while (i < 4);
}
