/* @orig func_00189610 0x00189610 */
#include "ps2types.h"

/* Callee declarations */
extern s32 math_rand_next_a(void);
extern void *res_build_data_dir(void);
extern void sprintf(void *a0, void *a1, ...);

/* Global variables */
extern u8 D_001F21BE;
extern u8 D_0022871D;
extern u8 D_0022871A;
extern u8 D_0022A044;
extern u8 D_00228722;
extern u8 D_00228888;
extern u8 D_002288B1;
extern s16 D_001F29F6;
extern u8 D_001EF64E;
extern u8 D_001F2980[];

extern u8 D_001E8978[];
extern u8 D_001E8988[];
extern u8 D_001E8998[];
extern u8 D_001E89A8[];
extern u8 D_001E89B8[];
extern u8 D_001E88F8[];
extern u8 D_001E8960[];

extern void *D_001EC460;
extern void *D_001EC464;
extern u32 D_001EC468;
extern void *D_001EB9C0[];

/*
 * func_00189610
 * Updates audio/speech or dialogue prompt state based on randomized
 * conditions, game flags, and mode identifiers, then dispatches the prompt
 * to func_0011AA40.
 */
void *res_build_loadscreen_path(void)
{
    u32 temp_stack;

    if (D_001F21BE != 0) {
        sprintf(D_001F2980, D_001E89B8, res_build_data_dir());
        return D_001F2980;
    }

    if (D_0022871D != 0 && D_0022871A == 1 && D_0022A044 < 3 && D_00228722 == 0) {
        D_0022871D = 0;
        sprintf(D_001F2980, D_001E8978, D_001E88F8, D_001E8960, D_001EC460, D_0022A044 + 1);
    } else {
        u32 rnd = (u32)math_rand_next_a() % 101;
        if (rnd < 30) {
            if (D_00228722 == 0 && D_00228888 != 0) {
                if (D_0022871A == 1 && ((u32)math_rand_next_a() & 1) == 0) {
                    temp_stack = D_001EC468;
                    sprintf(D_001F2980, D_001E8988, D_001E88F8, D_001E8960, D_001EC464, ((s8 *)&temp_stack)[D_0022A044]);
                } else {
                    sprintf(D_001F2980, D_001E8998, D_001E88F8, D_001E8960, D_001EC464, 7);
                }
            } else {
                u32 sub_rnd = (u32)math_rand_next_a() % 5;
                sprintf(D_001F2980, D_001E8978, D_001E88F8, D_001E8960, D_001EC464, sub_rnd + 1);
            }
        } else {
            s16 mode = D_001F29F6;
            if (mode == 7) {
                sprintf(D_001F2980, D_001E89A8, res_build_data_dir(), D_001EB9C0[21], D_002288B1 + 3);
            } else {
                sprintf(D_001F2980, D_001E89A8, res_build_data_dir(), D_001EB9C0[mode * 3], D_002288B1 + 1);
            }
        }
    }

    if (D_00228888 != 0 || (D_001F29F6 == 6 && D_002288B1 != 0)) {
        D_001EF64E = 1;
    } else {
        D_001EF64E = 0;
    }

    return D_001F2980;
}
