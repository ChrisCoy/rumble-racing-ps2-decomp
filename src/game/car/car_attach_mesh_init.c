/* @orig func_0013F4B0 0x0013F4B0 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern void render_obj_init(void *dst, u32 arg1, u32 arg2); /* func_00168230 */
extern void func_0013F280(void);
extern void car_attach_mesh_submit(void *obj); /* func_0013F250 */

/*
 * Structure definition based on accesses:
 * 0x0013F4B0:
 * Copies header from src (*src) to dst (*dst)
 * Calls func_00168230(&dst->unk_30, src->unk_04, *(u32 *)(src->unk_00 + 0x78))
 * Clears dst->unk_a4 = 0
 * Copies 16 bytes (quadword / vector) from src + 0x10 to dst + 0x20 (via MMI sq/lq or u32s):
 *   0013F4E8: addiu v1, s0, 0x20
 *   0013F4E4: addiu a0, s1, 0x10
 *   0013F4F0: lq/sq quadword copy
 * Clears dst->unk_14 = 0
 * Sets dst->unk_04 = func_0013F280 (0x0013F280)
 * Clears dst->unk_10 = 0
 * Sets dst->unk_08 = func_0013F250 (0x0013F250)
 * Clears dst->unk_0C = 0
 */

struct TargetObj {
    u32 unk_00;         /* 0x00 */
    void *func_ptr1;    /* 0x04 */
    void *func_ptr2;    /* 0x08 */
    u32 unk_0C;         /* 0x0C */
    u32 unk_10;         /* 0x10 */
    u32 unk_14;         /* 0x14 */
    u8 pad_18[8];       /* 0x18 - 0x1F */
    u32 unk_20[4];      /* 0x20 - 0x2F (16-byte copy from src+0x10) */
    u8 unk_30[0x74];    /* 0x30 */
    u32 unk_A4;         /* 0xA4 */
};

struct SourceObj {
    u32 *unk_00;        /* 0x00 */
    u32 unk_04;         /* 0x04 */
    u8 pad_08[8];       /* 0x08 */
    u32 unk_10[4];      /* 0x10 - 0x1F */
};

/*
 * Initializes an object instance at 'dst' from source template 'src'.
 */
void car_attach_mesh_init(struct SourceObj *src, struct TargetObj *dst)
{
    dst->unk_00 = (u32)src->unk_00;

    render_obj_init(&dst->unk_30, src->unk_04, src->unk_00[0x78 / 4]);

    dst->unk_A4 = 0;

    dst->unk_20[0] = src->unk_10[0];
    dst->unk_20[1] = src->unk_10[1];
    dst->unk_20[2] = src->unk_10[2];
    dst->unk_20[3] = src->unk_10[3];

    dst->unk_14 = 0;
    dst->unk_10 = 0;
    dst->func_ptr1 = (void *)func_0013F280;
    dst->func_ptr2 = (void *)car_attach_mesh_submit;
    dst->unk_0C = 0;
}
