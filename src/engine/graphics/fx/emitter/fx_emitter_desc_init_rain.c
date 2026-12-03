/* @orig func_0012FF30 0x0012FF30 */
#include "ps2types.h"

/* Initializes a weather/rain FX emitter descriptor (600 particles, flags 0x08081000, mode 4). */
void fx_emitter_desc_init_rain(u32 *desc, u32 o3d_ring, u32 user_data) {
    desc[0] = 0;
    desc[1] = 0;
    desc[2] = 0x08081000;
    desc[3] = 0x258;      /* 600 */
    desc[4] = 0x3D4CCCCD; /* 0.05f */
    desc[5] = o3d_ring;
    desc[10] = 0x3EE4306E;
    desc[11] = 0x3FC37165;
    desc[12] = 0x3E000000; /* 0.125f */
    desc[13] = 0x3F400000; /* 0.75f */
    desc[14] = 0x3F96CBE4;
    desc[15] = 0x3FC90FDB; /* pi/2 */
    desc[7] = 0;
    desc[8] = 0;
    desc[9] = 0;
    desc[16] = 0x40490FDB; /* pi */
    desc[28] = user_data;
    desc[29] = 0;
    desc[30] = 0;
    desc[6] = 4;
    desc[31] = 0;
    desc[32] = 0;
    desc[20] = 0x40480000; /* 3.125f */
}
