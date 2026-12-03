/* @orig func_00168350 0x00168350 */
#include "ps2types.h"

/*
 * func_00168350:
 * Process transform/matrix updates or trigger render/audio dispatch for an entity
 * based on flag bits and state conditions.
 */

extern void render_obj_draw(u8 *arg0, u32 *arg1); /* func_00168580 */
extern void dyn_shadow_render_obj(f32 param_1, void *param_2, void *param_3, void *param_4); /* func_001B5BF0 */
extern void shadow_project_and_draw(u8 *obj, u32 arg1, void *mat, void *eye_pos); /* func_001CEC10 */
extern void shadow_draw_cached(u8 *obj, u32 arg1, f32 *arg2); /* func_001CED60 */

extern u8 *g_scene_mgr; /* D_001EB0A8 */
extern u8 *D_001EDB00;
extern u8 D_001F21BC[];

void render_obj_draw_with_fx(u8 *obj, u32 param_2) {
    u32 flags;
    u8 *target;
    u8 state;
    u8 new_state;
    f32 stack_vec[4] __attribute__((aligned(16)));

    render_obj_draw(obj, (u32 *)param_2);

    /* Check global config / enable flag */
    if (*(u8 *)(*(s32 *)(*(s32 *)(g_scene_mgr + 4) + 0x1194) + (u32)D_001F21BC) != 0) {
        return;
    }

    flags = *(u32 *)(obj + 0x78);
    if ((flags & 1) == 0) {
        return;
    }

    if ((flags & 0x10) == 0) {
        s8 idx = *(s8 *)(obj + 0x88);
        u32 *sub = *(u32 **)(obj + 0x70);
        u8 *item = *(u8 **)((u8 *)sub + (idx << 2) + 0x20);
        if (item != NULL) {
            void **ptr = *(void ***)(item + 0x18);
            f32 fval = *(f32 *)(obj + 0x60);
            dyn_shadow_render_obj(fval, *ptr, (void *)param_2, obj);
        }
        return;
    }

    /* VU0 matrix * bounding-center vector transform into 16-byte-aligned stack_vec */
    {
        const f32 *vec_src = *(const f32 **)(*(u8 **)(*(u8 **)(obj + 0x70) + 0x10) + 0x20);
        ps2_vmul_mat4x4_v4(stack_vec, (const f32 *)obj, vec_src);
    }

    target = *(u8 **)(obj + 0x7C);
    if (target == NULL) {
        return;
    }

    new_state = (flags & 0x20) ? 1 : 2;

    target = *(u8 **)(obj + 0x7C);
    if (target == NULL) {
        return;
    }

    state = *(u8 *)(target + 0x25D9);
    if (state == 2) {
        if (new_state == 1) {
            if (*(u32 *)(target + 0x25DC) == *(u32 *)(D_001EDB00 + 0x178)) {
                shadow_draw_cached(target, param_2, stack_vec);
            } else {
                shadow_project_and_draw(target, param_2, obj, stack_vec);
            }
            *(u8 *)(target + 0x25D9) = new_state;
        } else {
            shadow_draw_cached(target, param_2, stack_vec);
            *(u8 *)(target + 0x25D9) = new_state;
        }
    } else if (state == 1 || state == 0) {
        if (*(u32 *)(target + 0x25DC) == *(u32 *)(D_001EDB00 + 0x178)) {
            shadow_draw_cached(target, param_2, stack_vec);
        } else {
            shadow_project_and_draw(target, param_2, obj, stack_vec);
        }
        *(u8 *)(target + 0x25D9) = new_state;
    } else {
        *(u8 *)(target + 0x25D9) = new_state;
    }
}
