/* @orig func_00134110 0x00134110 */
#include "ps2types.h"

/* Forward declarations of unknown callees */
extern u8 frustum_test_sphere(void *arg1, void *arg2, s32 arg3, f32 arg0);
extern void fx_emitter_render_billboards(void *arg0, void *arg1);
extern void fx_emitter_render_quads(void *arg0);
extern void fx_emitter_render_meshes(void *arg0);

struct SubStruct {
    u8 pad[10];
    u8 index;
};

struct ObjRef {
    u8 pad[8];
    u8 flags;
};

struct TargetObj {
    u8 pad0[4];
    s32 state;          /* +0x004 */
    u8 pad1[4];
    u32 flags;          /* +0x00c */
    u8 pad2[0xd4 - 0x10];
    f32 floatVal;       /* +0x0d4 */
    u8 pad3[8];
    u128 matrixRow;     /* +0x0e0 */
    u8 pad4[0x110 - 0x0f0];
    struct SubStruct *sub; /* +0x110 */
};

/**
 * func_00134110:
 * Checks condition flags and transforms coordinates using VU0 / COP2 macro
 * instructions if enabled, then dispatches to one of three state handler functions
 * based on the target object's state field.
 */
void fx_obj_render(struct TargetObj *obj, void **refPtr, u32 checkCondition)
{
    if ((checkCondition & 1) != 0) {
        s32 proceed = 0;
        void *ref = *refPtr;

        if (obj->sub == NULL) {
            proceed = 1;
        } else {
            u8 flags = *((const u8 *)refPtr + (u32)obj->sub->index * 8 + 8);
            if ((flags & 2) != 0) {
                proceed = 1;
            }
        }

        if (proceed) {
            u128 transformed[1] __attribute__((aligned(16)));
            f32 f = obj->floatVal;

            /* VU0 matrix multiply / coordinate transformation */
            ps2_vmul_mat4x4_v4((f32 *)transformed, (const f32 *)((const u8 *)ref + 0x180), (const f32 *)((const u8 *)obj + 0x0E0));

            if (frustum_test_sphere(transformed, ref, 0, f) == 1) {
                return;
            }
        } else {
            return;
        }
    }

    obj->flags |= 0x10000000;

    if (obj->state == 3) {
        fx_emitter_render_meshes(obj);
    } else if (obj->state == 2) {
        fx_emitter_render_quads(obj);
    } else {
        fx_emitter_render_billboards(obj, refPtr);
    }
}
