#include "ps2types.h"

extern u8 D_001EB3E0[];

#define CAR_SPEC_ENTRY_SIZE 0x74

/*
 * car_table_get_spec_entry (@orig func_0017F040)
 *
 * Returns a pointer to entry `index` in the 0x74-byte-stride car spec table.
 */
void *car_table_get_spec_entry(s32 index)
{
    return &D_001EB3E0[index * CAR_SPEC_ENTRY_SIZE];
}
