/* @orig func_001CB0D0 0x001CB0D0 */
#include "ps2types.h"

typedef struct {
    u32 field_00;
    u32 field_04;
    u8  pad_08[8];
    u32 field_10;
    u8  field_14;
} State_001ED9F4;

extern State_001ED9F4 * volatile D_001ED9F4;

/* Clears fields at offsets 0x00, 0x04, 0x10, and 0x14 in the global state struct. */
void fx_weather_sys_init(void) {
    D_001ED9F4->field_00 = 0;
    D_001ED9F4->field_04 = 0;
    D_001ED9F4->field_10 = 0;
    D_001ED9F4->field_14 = 0;
}
