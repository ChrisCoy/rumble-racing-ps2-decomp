/* @orig func_001CE640 0x001CE640 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern u32 gfx_build_quad_batch_vif(void *ptr, s32 size, u32 param3, u32 param4, void *stack_data);

/*
 * Global pointer reference
 * -0x3bf0($gp) -> DAT_001edb00
 */
extern u8 *D_001EDB00;

/*
 * func_001CE640
 *
 * Updates buffer indices and state for an audio/stream/data chunk at offset
 * 0x2584, increments modulo 2, and initiates a transfer or processing via
 * func_001BDEF0 with configured RGBA/palette parameters (0xff, 0xff, 0xfe, 0x80)
 * and offsets derived from D_001EDB00.
 */
void shadow_build_vif_packet(u8 *obj)
{
    u32 color_params[4];
    s32 index;

    *(u32 *)(obj + 0x25DC) = *(u32 *)(D_001EDB00 + 0x178);

    color_params[0] = 0xFF;
    color_params[1] = 0xFF;
    color_params[2] = 0xFE;
    color_params[3] = 0x80;

    index = *(s32 *)(obj + 0x2584) + 1;
    *(s32 *)(obj + 0x2584) = index;

    if (*(s32 *)(obj + 0x2584) == 2) {
        *(s32 *)(obj + 0x2584) = 0;
    }

    *(u32 *)(obj + 0x2580) = 0;

    /*
     * Index multiplication:
     * v0 = index << 4
     * v1 = (index << 4) - index = index * 15
     * v0 = v1 << 2 = index * 60
     * v0 = v1 + v0 = index * 75
     * v0 = v0 << 6 = index * 4800 (0x12C0)
     */
    *(u32 *)(obj + 0x2580) = gfx_build_quad_batch_vif(
        obj + *(s32 *)(obj + 0x2584) * 0x12C0,
        300,
        *(u32 *)(D_001EDB00 + 0x170),
        *(u32 *)(D_001EDB00 + 0x174),
        color_params
    );
}
