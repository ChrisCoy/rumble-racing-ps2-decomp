/* @orig func_00137460 0x00137460 */
#include "ps2types.h"

struct CarStuntBuffer {
    u8 pad_000[0xAAC];
    u8 moves[0x30];
    s8 count;
};

/**
 * Appends a stunt move code to the car's 48-byte stunt move buffer (+0xAAC)
 * if fewer than 48 entries are stored. Preserves `$a0` for caller 00137780.
 *
 * @orig func_00137460
 */
void car_stunt_push_move(struct CarStuntBuffer *car, u8 move_code)
{
    s32 index = car->count;

    if (index < 0x30) {
        car->count = (s8)(index + 1);
        car->moves[index] = move_code;
    }
    /* The original leaves $a0 intact and its original caller 00137780 keeps storing through $a0 after the jal. */
    {
        register struct CarStuntBuffer *keep_a0 __asm__("$4") = car;
        __asm__ volatile("" :: "r"(keep_a0));
    }
}
