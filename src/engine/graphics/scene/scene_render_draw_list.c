/* @orig func_0016B4C0 0x0016B4C0 */
#include "ps2types.h"

/*
 * External function prototypes
 */
extern void render_obj_draw(void *item, u32 context);
extern void dyn_shadow_render_obj(f32 param_1, void *param_2, void *param_3, void *param_4);
extern void shadow_project_and_draw(u8 *obj, u32 arg1, void *mat, void *eye_pos);
extern void shadow_draw_cached(void *arg0, u32 context, void *vec);

/*
 * Global variables / pointers
 */
extern void *g_scene_mgr;
extern void *D_001EDB00;
extern u8 D_001F21BC[];

/*
 * func_0016B4C0:
 * Iterates through an array of objects, filters and processes elements,
 * performs COP2 vector matrix-vector transformations if flags are set,
 * and updates sub-components with callee notifications.
 */
void scene_render_draw_list(void) {
    u8 *base_obj;
    u32 ctx;
    u32 count;
    void **write_ptr;
    void **read_ptr;
    void **filter_end;
    void *item;
    u8 is_active;
    u8 vec_out[16] __attribute__((aligned(16)));

    base_obj = *(u8 **)((u8 *)g_scene_mgr + 4);
    ctx = *(u32 *)base_obj;
    count = *(u32 *)(base_obj + 0xCCC);
    write_ptr = (void **)(base_obj + 0xCD4);
    read_ptr = write_ptr;

    is_active = (D_001F21BC[*(u32 *)(base_obj + 0x1194)] != 0) ? 0 : 1;

    for (; (s32)count > 0; count--) {
        item = *read_ptr;
        if (is_active) {
            if (*(u32 *)((u8 *)item + 0x78) & 1) {
                *write_ptr = item;
                write_ptr++;
            }
        }
        render_obj_draw(item, ctx);
        read_ptr++;
    }

    if (!is_active) {
        return;
    }

    filter_end = write_ptr;
    read_ptr = (void **)(base_obj + 0xCD4);
    write_ptr = read_ptr; /* second pass compacts in place from the list start */

    while (read_ptr < filter_end) {
        item = *read_ptr;
        if (!(*(u32 *)((u8 *)item + 0x78) & 0x10)) {
            *write_ptr = item;
            write_ptr++;
        } else {
            u8 *sub_obj = *(u8 **)((u8 *)item + 0x7C);
            if (sub_obj != NULL) {
                u8 mode;
                u8 state;

                /* COP2 vector transformation:
                 * lqc2 v0-v3 from item[0..3]
                 * lqc2 v4 from *(item->0x70->0x10->0x20)
                 * vmulabc / vmaddabc matrix transform into vec_out
                 */
                {
                    const f32 *in_vec = *(const f32 **)(*(const u8 **)(*(const u8 **)((const u8 *)item + 0x70) + 0x10) + 0x20);
                    ps2_vmul_mat4x4_v4((f32 *)vec_out, (const f32 *)item, in_vec);
                }

                if (*(u32 *)((u8 *)item + 0x78) & 0x20) {
                    mode = 1;
                } else {
                    mode = 2;
                }

                state = *(u8 *)(sub_obj + 0x25D9);
                if (state == 2) {
                    if (mode == 1) {
                        u32 val = *(u32 *)(*(u8 **)D_001EDB00 + 0x178);
                        if (*(u32 *)(sub_obj + 0x25DC) == val) {
                            shadow_draw_cached(sub_obj, ctx, vec_out);
                        } else {
                            shadow_project_and_draw(sub_obj, ctx, item, vec_out);
                        }
                    } else {
                        shadow_draw_cached(sub_obj, ctx, vec_out);
                    }
                    *(u8 *)(sub_obj + 0x25D9) = mode;
                } else if (state == 1 || state == 0) {
                    u32 val = *(u32 *)(*(u8 **)D_001EDB00 + 0x178);
                    if (*(u32 *)(sub_obj + 0x25DC) == val) {
                        shadow_draw_cached(sub_obj, ctx, vec_out);
                    } else {
                        shadow_project_and_draw(sub_obj, ctx, item, vec_out);
                    }
                    *(u8 *)(sub_obj + 0x25D9) = mode;
                } else {
                    *(u8 *)(sub_obj + 0x25D9) = mode;
                }
            }
        }
        read_ptr++;
    }

    read_ptr = (void **)(base_obj + 0xCD4);
    while (read_ptr < write_ptr) {
        item = *read_ptr;
        u8 *info = *(u8 **)((u8 *)item + 0x70);
        u8 *sub_node = *(u8 **)(info + 0x20);
        if (sub_node != NULL) {
            f32 param = *(f32 *)((u8 *)item + 0x60);
            u32 sub_param = **(u32 **)(sub_node + 0x18);
            dyn_shadow_render_obj(param, (void *)sub_param, (void *)ctx, item);
        }
        read_ptr++;
    }
}
