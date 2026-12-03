/* @orig func_00153E40 0x00153E40 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern u32 track_ai_find_nearest_node(f32 *point, s32 check_flags); /* func_00175000 */
extern f32 track_query_ground(u32, f32 *, u32); /* func_00162670 */

/*
 * Global variables ($gp relative in original binary)
 */
extern u8 D_001F21BE;       /* offset 0xace from gp */
extern void *D_001F1F00;    /* offset 0x810 from gp */
extern u32 D_001F1F10;      /* offset 0x820 from gp */
extern u8 *D_001F2740;      /* offset 0x1050 from gp */

/*
 * func_00153E40:
 * Looks up or initializes transform/state data depending on a global flag.
 * If flag is set, initializes outputs with default values.
 * Otherwise, performs a lookup via func_00175000 and computes a float value via func_00162670.
 */
void track_query_ground_fallback(u32 *outPtr, u32 key, f32 *outVal, u32 *outVec4)
{
    if (D_001F21BE != 0) {
        if (outPtr != NULL) {
            *outPtr = (u32)D_001F1F00;
        }
        if (outVal != NULL) {
            u16 idx = *(u16 *)D_001F1F00;
            f32 *data = (f32 *)(D_001F1F10 + ((u32)idx << 4));
            *outVal = data[1];
        }
        if (outVec4 != NULL) {
            outVec4[0] = 0;
            outVec4[1] = 0x3f800000; /* 1.0f */
            outVec4[2] = 0;
            outVec4[3] = 0x3f800000; /* 1.0f */
        }
    } else {
        s32 index = (s32)track_ai_find_nearest_node((f32 *)key, 0);
        if (index >= 0) {
            f32 tempVec[4];
            f32 *src = (f32 *)(D_001F2740 + (index << 5));

            tempVec[0] = src[1];
            tempVec[1] = src[2];
            tempVec[2] = src[3];
            *(u32 *)&tempVec[3] = 0x3f800000; /* 1.0f */

            *outVal = track_query_ground((u32)outPtr, tempVec, (u32)outVec4);
        }
    }
}
