#include "ps2types.h"

extern u8 D_001EB4D0[];

#define CAR_TUNE_ENTRY_SIZE 0x38

/*
 * car_table_get_tune_entry (@orig func_0017F060)
 *
 * Returns a pointer to entry `index` in the 0x38-byte-stride car tuning table.
 */
u8 *car_table_get_tune_entry(s32 index)
{
    return D_001EB4D0 + index * CAR_TUNE_ENTRY_SIZE;
}
