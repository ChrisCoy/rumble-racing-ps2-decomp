/* @orig func_001D0C80 0x001D0C80 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern void hud_draw_element(f32 arg0, f32 arg1, f32 arg2, void *arg3, void *arg4); /* func_001D6F30 */

/*
 * Global data referenced via $gp offsets:
 * $gp - 0x3af8 corresponds to D_XXXXXXXX
 * $gp - 0x3af4 corresponds to D_XXXXXXXX + 4
 * $gp - 0x3af0 corresponds to D_XXXXXXXX + 8
 * Indexed with stride 0x100 (256 bytes) per entry.
 */
struct GpEntry {
    f32 unk0;
    f32 unk4;
    f32 unk8;
    u8 pad[0x100 - 12];
};

extern struct GpEntry D_001EDBF8[];

struct ObjStruct {
    u8 pad0[0x90];
    u8 subobj[0xbb6];
    u8 index;       /* 0xc46 */
    u8 pad1[0x35];
    f32 val_c7c;    /* 0xc7c */
};

struct __attribute__((aligned(16))) StackStruct {
    f32 x;
    f32 y;
    u32 z;
    f32 w;
};

/*
 * func_001D0C80
 *
 * Computes offset positions based on an indexed global table and calls func_001D6F30.
 * In R5900 ABI:
 * - $f12 is param 0 (f32)
 * - $f13 is param 1 (f32)
 * - $a0 is param 2 (ptr)
 */
void hud_tach_draw_needle(f32 param1, f32 param2, struct ObjStruct *obj) {
    struct StackStruct stackData;
    u32 idx = obj->index;
    f32 c7c = obj->val_c7c;
    f32 baseVal = D_001EDBF8[idx].unk8;
    f32 scaled = baseVal * 0.017f; /* 0x3c8b4396 */

    stackData.x = c7c;
    stackData.y = c7c;
    stackData.z = 0;
    stackData.w = 0.5f; /* 0x3f000000 */

    hud_draw_element(
        scaled + D_001EDBF8[idx].unk0 + param1,
        scaled + D_001EDBF8[idx].unk4 + param2,
        baseVal * 1.3f, /* 0x3fa66666 */
        &obj->subobj,
        &stackData
    );
}
