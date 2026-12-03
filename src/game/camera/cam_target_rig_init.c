/* @orig func_00156960 0x00156960 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern void *heap_alloc(s32 size, s32 type, s32 alignment);
extern void *phys_body_create_sphere(void *param1);

/*
 * Structures and Globals
 *
 * The loop runs 2 iterations (i = 0, 1) over an array of structures of size 0x14 (20 bytes).
 * In the binary, the array is accessed relative to $gp at offset 0x4B0:
 *   gp + 0x4B0: field 0x00
 *   gp + 0x4B4: struct pointer (allocated with func_00120E60(0x34, 2, 0x40))
 *   gp + 0x4B8: field 0x08
 *   gp + 0x4BC: field 0x0C
 *   gp + 0x4C0: field 0x10
 *
 * Each allocated buffer is 0x34 bytes. Offsets 0x00, 0x04, 0x08, and 0x10..0x30
 * are cleared to 0, while offset 0x0C is populated with the result of func_00148FB0.
 */

struct SubData {
    u32 f00;
    u32 f04;
    u32 f08;
    u32 f0c;
    u32 f10;
    u32 f14;
    u32 f18;
    u32 f1c;
    u32 f20;
    u32 f24;
    u32 f28;
    u32 f2c;
    u32 f30;
};

struct GpEntry {
    u32 f00;
    struct SubData *data;
    u32 f08;
    u32 f0c;
    u32 f10;
};

#define D_00156960_array ((struct GpEntry *)(ps2_gp + 0x4B0))

/*
 * Initializes 2 entries of GpEntry and allocates/sets up their corresponding SubData.
 */
void cam_target_rig_init(void) {
    s32 i;
    for (i = 0; i < 2; i++) {
        struct SubData *data;
        /* one block at sp+0x20: [0..5] params, [8..11] sqc2 vf0 @+0x20, [12] 1.0 @+0x30 */
        f32 blk[16] __attribute__((aligned(16)));

        D_00156960_array[i].f00 = 0;
        D_00156960_array[i].f08 = 0;
        D_00156960_array[i].f0c = 0;
        D_00156960_array[i].f10 = 0;

        data = (struct SubData *)heap_alloc(0x34, 2, 0x40);
        D_00156960_array[i].data = data;

        data->f00 = 0;
        data->f04 = 0;
        data->f08 = 0;
        data->f10 = 0;
        data->f14 = 0;
        data->f18 = 0;
        data->f1c = 0;
        data->f20 = 0;
        data->f24 = 0;
        data->f28 = 0;
        data->f2c = 0;
        data->f30 = 0;

        /*
         * Stack layout at 0x20($sp) - 0x34($sp):
         * 0x20: 1.0f (0x3f800000)
         * 0x24: 37.546638f (0x42162fc2)
         * 0x28: 0.0f
         * 0x2c: 0.0f
         * 0x30: 1.0f (0x3f800000)
         * 0x34: 0.0f
         * At 0x40($sp) - 0x50($sp):
         * 0x50: 1.0f (0x3f800000)
         */
        blk[0] = 1.0f;
        blk[1] = 37.546638f; /* 0x42162fc2 */
        blk[2] = 0.0f;
        blk[3] = 0.0f;
        blk[4] = 1.0f;
        blk[5] = 0.0f;
        blk[8] = 0.0f; blk[9] = 0.0f; blk[10] = 0.0f; blk[11] = 1.0f;  /* sqc2 vf0 */
        blk[12] = 1.0f;

        data->f0c = (u32)phys_body_create_sphere(blk);
    }
}
