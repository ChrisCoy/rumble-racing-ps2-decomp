/* @orig func_00134BB0 0x00134BB0 */
#include "ps2types.h"

/* Maps a track surface type (0..19) to its FX parameter word or sentinel (-1 / -2 / 0x1C). */
s32 fx_get_surface_param(u32 surface_type) {
    switch (surface_type) {
    case 0:
    case 1:
    case 2:
    case 13:
    case 14:
    case 16:
        return -1;
    case 3:
    case 4:
        return 0x1c;
    case 5:
    case 9:
    case 10:
    case 11:
        return (s32)GP32(-0x73e0 + (s32)surface_type * 20);
    default:
        return -2;
    }
}
