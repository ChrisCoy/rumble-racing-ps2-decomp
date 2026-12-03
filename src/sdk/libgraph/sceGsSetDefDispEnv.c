/* @orig func_00100248 0x00100248 */
#include "ps2types.h"

/* Unknown callees */
extern s16 *gs_get_graph_state(void);
extern void printf(u32);

/**
 * sceGsSetDefDispEnv implementation (or equivalent display environment setup).
 * Sets up a GS display environment structure (u64 array / DISPENV packet).
 */
void sceGsSetDefDispEnv(u64 *dispEnv, s32 psm_in, s32 width_in, s32 height_in, s32 dx_in, s32 dy_in) {
    s16 psm = (s16)psm_in;
    s16 width = (s16)width_in;
    s16 height = (s16)height_in;
    s16 dx = (s16)dx_in;
    s16 dy = (s16)dy_in;
    s16 *gsMode;
    s16 mode;
    s16 tv;
    s16 interlace;
    u64 pmode;
    u64 smode2;
    u64 disp;
    s32 magh;
    s32 w;
    s32 h;
    s32 x;
    s32 y;

    gsMode = gs_get_graph_state();
    dispEnv[0] = 0x66;

    mode = gsMode[0];
    if (mode == 0) {
        pmode = 2;
    } else {
        if (gsMode[2] == 0) {
            pmode = 1;
        } else {
            pmode = 3;
        }
    }
    dispEnv[1] = pmode;

    smode2 = ((u64)(psm & 0xf) << 15) | ((u64)(((width + 0x3f) >> 6) & 0x3f) << 9);
    dispEnv[2] = smode2;

    tv = gsMode[1];
    if (tv == 2) {
        if (mode == 1) {
            magh = (width + 0x9ff) / width;
            y = (dy + 0x32) & 0xfff;
            x = (dx * magh + 0x27c) & 0xfff;
            w = magh * width - 1;
            interlace = gsMode[2];
            if (interlace == 0) {
                h = height - 1;
            } else {
                h = height * 2 - 1;
            }
            disp = ((u64)(magh - 1) << 23) |
                   ((u64)w << 32) |
                   ((u64)h << 44) |
                   ((u64)x) |
                   ((u64)y << 12);
            dispEnv[3] = disp;
        } else {
            magh = (width + 0x9ff) / width;
            y = (dy + 0x19) & 0xfff;
            x = (dx * magh + 0x27c) & 0xfff;
            w = magh * width - 1;
            h = height - 1;
            disp = ((u64)(magh - 1) << 23) |
                   ((u64)w << 32) |
                   ((u64)h << 44) |
                   ((u64)x) |
                   ((u64)y << 12);
            dispEnv[3] = disp;
        }
    } else if (tv == 3) {
        if (mode == 1) {
            magh = (width + 0x9ff) / width;
            y = (dy + 0x48) & 0xfff;
            x = (dx * magh + 0x290) & 0xfff;
            w = magh * width - 1;
            interlace = gsMode[2];
            if (interlace == 0) {
                h = height - 1;
            } else {
                h = height * 2 - 1;
            }
            disp = ((u64)(magh - 1) << 23) |
                   ((u64)w << 32) |
                   ((u64)h << 44) |
                   ((u64)x) |
                   ((u64)y << 12);
            dispEnv[3] = disp;
        } else {
            magh = (width + 0x9ff) / width;
            y = (dy + 0x24) & 0xfff;
            x = (dx * magh + 0x290) & 0xfff;
            w = magh * width - 1;
            h = height - 1;
            disp = ((u64)(magh - 1) << 23) |
                   ((u64)w << 32) |
                   ((u64)h << 44) |
                   ((u64)x) |
                   ((u64)y << 12);
            dispEnv[3] = disp;
        }
    } else {
        printf(0x1e5980);
    }

    dispEnv[4] = 0;
}
