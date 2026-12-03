#include "ps2types.h"

/* 7-byte string copy helper matching the original word+half+byte copy of "\DATA\". */
struct DataPrefix7 {
    f32 f0;
    s16 h4;
    u8 b6;
};

extern struct DataPrefix7 D_001E88F8; /* "\DATA\" */
extern struct DataPrefix7 D_001F2960; /* output dir buffer */
extern u8 D_001F21BE;                 /* in-frontend flag */
extern s16 D_001F29F6;                /* current track index */
extern void *D_001EB9C0[];            /* track folder code table (stride 3 ptrs) */
extern u8 D_001E8950[];               /* "%sLOC%s\" */
extern u8 D_001E8948[];               /* "%s%s" */
extern u8 D_001E8960[];               /* "FEND\" */

extern void sprintf(struct DataPrefix7 *dst, void *fmt, void *arg0, void *arg1); /* func_0011AA40 */

/*
 * res_build_data_dir (@orig func_00189570)
 *
 * Formats the active resource directory into D_001F2960: "\DATA\LOC<id>\"
 * during races (D_001F21BE == 0) or "\DATA\FEND\" in the frontend.
 */
struct DataPrefix7 *res_build_data_dir(void)
{
    D_001F2960.f0 = D_001E88F8.f0;
    D_001F2960.h4 = D_001E88F8.h4;
    D_001F2960.b6 = D_001E88F8.b6;

    if (D_001F21BE == 0) {
        sprintf(&D_001F2960, D_001E8950, &D_001E88F8, D_001EB9C0[D_001F29F6 * 3]);
    } else {
        sprintf(&D_001F2960, D_001E8948, &D_001E88F8, D_001E8960);
    }

    return &D_001F2960;
}
