/* @orig func_0014FCF0 0x0014FCF0 */
#include "ps2types.h"

/*
 * func_0014FCF0:
 * Initializes or sets up an object using parameters from another structure.
 * Calls func_0014C510 to check a condition; if successful, copies two 64-byte blocks
 * (using 128-bit quadword loads/stores via MMI / u128; copied per quadword so -Os
 * does not emit a memcpy call), clears a 2x4 32-bit array,
 * sets function pointers / vtable entries, clears fields, and returns 1.
 * Otherwise returns 0.
 */

extern s32 phys_collider_base_init(void *obj, const void *src);
extern void phys_box_resolve_contacts(f32 f12, void *param_2, u8 *param_3, u8 *param_4);
extern void phys_box_sample_ground(u8 *obj, void *pos);
extern void phys_box_transform_corners(u8 *obj, const f32 *mat);

typedef struct {
    u128 q[4];
} QuadBlock64;

typedef struct ObjectState {
    void (*fn0)(void);        /* 0x000 */
    void (*fn1)(u8 *, void *); /* 0x004 */
    void (*fn2)(void);        /* 0x008 */
    u8 pad0[0x1d8];           /* 0x00c - 0x1e3 */
    u8 byte_1E4;              /* 0x1e4 */
    u8 pad1[3];
    u32 field_1E8;            /* 0x1e8 */
    u8 pad2[0x24];            /* 0x1ec - 0x20f */
    QuadBlock64 block1;       /* 0x210 - 0x24f */
    QuadBlock64 block2;       /* 0x250 - 0x28f */
    u8 pad3[0x120];           /* 0x290 - 0x3af */
    u32 matrix[2][4];         /* 0x3b0 - 0x3cf (offset 0xec * 4 = 0x3b0) */
} ObjectState;

typedef struct SourceData {
    u8 pad0[0xa0];            /* 0x000 - 0x09f */
    QuadBlock64 block1;       /* 0x0a0 - 0x0df */
    QuadBlock64 block2;       /* 0x0e0 - 0x11f */
} SourceData;

s32 phys_box_collider_init(ObjectState *dst, const SourceData *src) {
    s32 i;
    s32 j;

    if (phys_collider_base_init(dst, src) == 0) {
        return 0;
    }

    /* 64-byte quadword copy from src + 0xa0 to dst + 0x210 */
    for (i = 0; i < 4; i++) {
        dst->block1.q[i] = src->block1.q[i];
    }

    /* 64-byte quadword copy from src + 0xe0 to dst + 0x250 */
    for (i = 0; i < 4; i++) {
        dst->block2.q[i] = src->block2.q[i];
    }

    /* Clear 2x4 array at dst + 0x3b0 */
    for (i = 0; i < 2; i++) {
        for (j = 0; j < 4; j++) {
            dst->matrix[i][j] = 0;
        }
    }

    dst->fn0 = (void (*)(void))phys_box_resolve_contacts;
    dst->fn1 = phys_box_sample_ground;
    dst->fn2 = phys_box_transform_corners;
    dst->field_1E8 = 0;
    dst->byte_1E4 = 0;

    return 1;
}
