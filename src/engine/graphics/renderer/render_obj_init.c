/* @orig func_00168230 0x00168230 */
#include "ps2types.h"

/*
 * func_00168230 - Initializes an object structure, including setting up an identity matrix
 * (via 128-bit vector/MMI instructions), configuring pointers/flags, and computing a clamped
 * rate factor based on source parameters before tail-jumping to func_00168170.
 */

extern void func_00168170(void *obj);

struct ObjectSub {
    u8 pad0[0x10];
    s32 val0;      /* +0x10 */
    s32 val1;      /* +0x14 */
    s32 val2;      /* +0x18 */
    s32 val3;      /* +0x1c */
    u8 pad20[0x40];
    f32 scale;     /* +0x60 */
};

struct Object {
    /* 0x00: 4x4 matrix initialized to identity */
    f32 m[4][4];
    u8 pad40[0x24]; /* +0x40 */
    f32 unk64;     /* +0x64 */
    u8 pad68[8];
    struct ObjectSub *sub; /* +0x70 */
    u32 unk74;     /* +0x74 */
    u32 flags;     /* +0x78 */
    u32 unk7c;     /* +0x7c */
    f32 rate;      /* +0x80 */
    u32 unk84;     /* +0x84 */
    u8 unk88;      /* +0x88 */
    u8 pad89;
    u16 unk8a;     /* +0x8a */
};

_Static_assert(__builtin_offsetof(struct Object, sub) == 0x70, "sub");
_Static_assert(__builtin_offsetof(struct Object, unk8a) == 0x8a, "8a");

void render_obj_init(struct Object *obj, struct ObjectSub *sub, u32 flags)
{
    /*
     * The original function begins with R5900 MMI instructions setting up a 4x4 identity matrix:
     *   0x00168230: sqc2 / sq / mmi identity matrix setup across obj->m (0x00 - 0x3f)
     */
    obj->m[0][0] = 1.0f;
    obj->m[0][1] = 0.0f;
    obj->m[0][2] = 0.0f;
    obj->m[0][3] = 0.0f;

    obj->m[1][0] = 0.0f;
    obj->m[1][1] = 1.0f;
    obj->m[1][2] = 0.0f;
    obj->m[1][3] = 0.0f;

    obj->m[2][0] = 0.0f;
    obj->m[2][1] = 0.0f;
    obj->m[2][2] = 1.0f;
    obj->m[2][3] = 0.0f;

    obj->m[3][0] = 0.0f;
    obj->m[3][1] = 0.0f;
    obj->m[3][2] = 0.0f;
    obj->m[3][3] = 1.0f;

    obj->sub = sub;
    obj->flags = flags;
    obj->unk88 = 0;
    obj->unk74 = 0;
    obj->unk7c = 0;

    if (sub != NULL) {
        obj->unk64 = sub->scale;
        obj->unk84 = 0;

        if (sub->val0 != sub->val1 || sub->val0 != sub->val2 || sub->val0 != sub->val3) {
            f32 val;
            obj->flags |= 4;
            val = 0.5f / sub->scale;

            if (val < 0.1f) {
                val = 0.1f;
            } else if (val > 2.5f) {
                val = 2.5f;
            }

            obj->rate = val;
        }
    }

    obj->unk8a = 0;
    func_00168170(obj);
}
