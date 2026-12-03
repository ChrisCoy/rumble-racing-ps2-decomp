/* @orig func_00125E30 0x00125E30 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern s32 cdrom_close(u32);

/*
 * Global variables at specific gp-relative / absolute addresses
 * Note: gp offsets in disassembly:
 * -0x1d18($gp): D_00125E30_gp_e2e8 (count/max index)
 * -0x1d14($gp): D_00125E30_gp_e2ec (min index)
 * -0x1d1b($gp): D_00125E30_gp_e2e5 (flag byte)
 * -0x1b44($gp): D_00125E30_gp_e4bc (flag / condition)
 * -0x1b48($gp): D_00125E30_gp_e4b8 (flag / condition)
 * -0x1d10($gp): D_00125E30_gp_e2f0 (array of structs, stride 0xD8 = 216 bytes)
 */
extern s32 D_001EF9D8;
extern s32 D_001EF9DC;
extern u8  D_001EF9D5;
extern s32 D_001EFBAC;
extern s32 D_001EFBA8;

struct Element {
    u32 data;
    u8 pad[0xD4];
};

extern struct Element D_001EF9E0[];

/*
 * func_00125E30:
 * Validates index `index` within bounds [D_001EF9DC, D_001EF9D8].
 * If valid, checks state flags and calls func_00122270 on element's first word.
 * On success (func_00122270 returns 0), decrements both bounds and returns `index`.
 * Otherwise returns -1.
 */
s32 stream_slot_close(s32 index)
{
    if (index > D_001EF9D8 || index < 0) {
        return -1;
    }

    if (index < D_001EF9DC) {
        return -1;
    }

    if (D_001EF9D5 != 0) {
        return -1;
    }

    if (D_001EFBAC != 0 && index > 0) {
        return -1;
    }

    if (D_001EFBA8 != 0 && index > 0) {
        return -1;
    }

    if (cdrom_close(D_001EF9E0[index].data) != 0) {
        return -1;
    }

    D_001EF9DC--;
    D_001EF9D8--;

    return index;
}
