/* @orig func_0015BB90 0x0015BB90 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern void *heap_alloc(s32 size, s32 align, s32 flags);
extern void cam_rig_copy_params(void *obj, void *src);
extern void cam_chase_update(void);
extern void cam_chase_on_reset(void);
extern s32 cam_chase_eval_matrix(u8 *obj, u32 unused, f32 *outMat);

extern f32 sqrtf(f32);

struct SourceData {
    u8 pad0[0x1C];
    f32 val1C;
    f32 val20;
    f32 val24;
    f32 val28;
    f32 val2C;
    u16 flags30;
    u16 flags32;
};

struct TargetObject {
    u8 pad0[0x20];
    void (*fn20)(void);
    void (*fn24)(void);
    u8 pad28[0x20];
    void (*fn48)(void);
    u8 pad4C[0x44];
    u128 zeroVec90;     /* cleared via sq $zero, 0x90($a0) */
    f32 lengthA0;
    f32 xA4;
    f32 yA8;
    f32 zAC;
    f32 xB0;
    f32 yB4;
    f32 zB8;
    f32 unkBC;
    f32 unkC0;
    u16 flagsC4;
    u16 flagsC6;
};

/*
 * func_0015BB90:
 * Allocates and initializes an object from a source parameter.
 * Sets function pointers, clears vector at offset 0x90, copies coordinates and flags,
 * and if flag & 1 is set, computes 2D length: sqrt(x*x + y*y).
 */
struct TargetObject *cam_chase_rig_create(struct SourceData *src)
{
    void *allocated = heap_alloc(0xD0, 2, 0x40);
    /* func_00156F50 returns nothing: the original keeps using $a0 (= the allocation) after the call, which only
       works because the original 00156F50 leaves $a0/$v0 untouched. The object is the allocation itself. */
    struct TargetObject *obj = (struct TargetObject *)allocated;
    cam_rig_copy_params(allocated, src);

    obj->fn20 = cam_chase_update;
    obj->fn24 = cam_chase_on_reset;

    obj->xB0 = src->val1C;
    obj->xA4 = src->val1C;
    obj->yB4 = src->val20;
    obj->yA8 = src->val20;
    obj->zB8 = src->val24;
    obj->zAC = src->val24;
    obj->unkBC = src->val28;
    obj->unkC0 = src->val2C;

    obj->flagsC4 = src->flags30;
    obj->flagsC6 = src->flags32;

    obj->fn48 = cam_chase_eval_matrix;
    obj->zeroVec90 = (u128){0, 0};

    if (obj->flagsC6 & 1) {
        obj->lengthA0 = __builtin_sqrtf((obj->yA8 * obj->yA8) + (obj->xA4 * obj->xA4));
    }

    return obj;
}
