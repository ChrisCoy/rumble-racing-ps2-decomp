/* @orig func_00156B00 0x00156B00 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern u32 cam_director_get_active(s32 param_1); /* func_0015DA30 */
extern void cam_director_select_slot(s32 index, s32 mode); /* func_0015C9A0 */

/*
 * Target function: func_00156B00
 * Address: 0x00156B00
 *
 * Configures per-slot/index state tables based on an index parameter and a float value.
 * Index scaling is index * 20 (0x14 bytes per entry).
 */
void cam_target_rig_attach(s32 index, s32 int_value, f32 float_value)
{
    extern u8 D_001F1CA0[];
    extern u8 D_001F1BA4[];
    extern u8 D_001F1BA8[];
    extern u8 D_001F1BA0[];
    extern u8 D_001F1BAC[];
    extern u8 D_001F1CA8[];
    extern u8 D_001F1CAC[];
    extern u8 D_001F1CB0[];
    extern u8 D_001F1CA4[];

    s32 offset = index * 20;
    u8 *slot_ptr = *(u8 **)&D_001F1CA0[offset];
    u8 *base_ptr = *(u8 **)&D_001F1BA4[offset];
    u32 *active = (u32 *)cam_director_get_active(index);

    if (active[0x44 / sizeof(u32)] & 1) {
        cam_director_select_slot(index, 2);
    }

    if (slot_ptr != NULL) {
        u8 **slot_store = (u8 **)&D_001F1BA8[offset];
        if (*slot_store == NULL) {
            *slot_store = slot_ptr;
        }
    }

    *(s32 *)&D_001F1BA0[offset] = int_value;
    *(f32 *)&D_001F1BAC[offset] = float_value;

    *(u8 **)&D_001F1CA8[offset] = *(u8 **)(base_ptr + 0x0C) + 0xA0;
    *(u8 **)&D_001F1CAC[offset] = *(u8 **)(base_ptr + 0x0C) + 0x60;
    *(u8 **)&D_001F1CB0[offset] = *(u8 **)(base_ptr + 0x0C) + 0x80;
    *(u8 **)&D_001F1CA4[offset] = base_ptr;
}
