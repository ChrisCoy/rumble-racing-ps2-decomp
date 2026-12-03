/* @orig func_001CBF20 0x001CBF20 */
#include "ps2types.h"

/* Forward declarations */
void gfx_plate_tex_init(void);
extern s32 gs_vram_alloc_texture(s32 a0, s32 a1);
extern s32 gs_vram_alloc(void *a0, s32 a1);

extern u8 *D_001EDAA0; /* lw $s0, -0x3c50($gp) -> 0x001EDAA0 */
extern u8 D_001F0260;  /* addiu $a0, $gp, -0x1490 -> 0x001F0260 */

struct ChannelConfig {
    s32 field_00;
    s32 field_04;
    s32 field_08;
    s32 field_0C;
    s32 field_10;
    s32 field_14;
    u8 pad_18[8];
    u128 zero_init; /* 0x20: cleared with sq $zero, 0x20($s0) */
};

/*
 * func_001CBF20
 *
 * Initializes sound/audio channel configurations.
 * Iterates through 2 channel structures (each 0x30 bytes),
 * clearing a 128-bit vector at offset 0x20, initializing
 * fields via helper calls, calculating bit positions for
 * powers of two (0x80 and 0x20), and clearing offset 0x60.
 */
void gfx_plate_tex_init(void) {
    struct ChannelConfig *cfg;
    s32 i;

    cfg = (struct ChannelConfig *)D_001EDAA0;
    *(s32 *)((u8 *)cfg + 0x60) = 0;

    for (i = 0; i < 2; i++) {
        s32 val;
        s32 shift;

        /* sq $zero, 0x20($s0) (MMI 128-bit store) */
        cfg->zero_init = (u128){0, 0};

        cfg->field_00 = gs_vram_alloc_texture(0x80, 0x20);
        cfg->field_04 = gs_vram_alloc(&D_001F0260, 1);

        val = 0x2c;
        if (((cfg->field_00 >> 16) & 3) == 0) {
            val = 0x24;
        }
        cfg->field_08 = val;
        cfg->field_0C = 2;

        /* plzcw $a1, $a0 for 0x80 (plzcw(128) = 24, shift = 30 - 24 = 6) */
        shift = 0x1e - __builtin_clz(0x80);
        if ((1 << shift) != 0x80) {
            shift++;
        }
        cfg->field_10 = shift;

        /* plzcw $a1, $a0 for 0x20 (plzcw(32) = 26, shift = 30 - 26 = 4) */
        shift = 0x1e - __builtin_clz(0x20);
        if ((1 << shift) != 0x20) {
            shift++;
        }
        cfg->field_14 = shift;

        cfg++;
    }
}
