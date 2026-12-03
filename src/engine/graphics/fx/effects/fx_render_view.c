/* @orig func_00134890 0x00134890 */
#include "ps2types.h"

/* Forward declarations of callees */
extern void camera_set_current(s32 a0);
extern s32  frustum_test_sphere(f32 *pos, u8 *boxData, u32 axisIndex, f32 radius);
extern void fx_emitters_cull_visible(void *a0, void *a1);
extern void fx_sort_draw_list(void *a0, s32 a1, s32 a2);
extern void fx_obj_render(void *obj, void *refPtr, u32 checkCondition);

/* External global pointer */
/* list head lives at gp-0x7DC (0x001F0F14) */

typedef struct ItemEntry {
    void *item;
    f32   dist;
} ItemEntry;

/* Candidate list shared with func_001346D0 / func_0012E9C0, which address the
 * pointer table at +0xFA0 and the count at +0x1770 relative to the entries. */
typedef struct CandidateList {
    ItemEntry  entries[500];   /* +0x000 */
    ItemEntry *ptrs[500];      /* +0xFA0 */
    s32        count;          /* +0x1770 */
} CandidateList;

extern u8 *D_FFFFF824;         /* object list head (gp-0x7DC) */

/**
 * func_00134890 - Collect visible objects into a candidate list (max 500),
 * let func_001346D0 add more, sort by depth and process each one.
 */
void fx_render_view(void *arg0)
{
    CandidateList list;
    f32 transformed_pos[4] __attribute__((aligned(16)));
    f32 diff_dist = 0.0f;
    u8 *node;
    s32 i;
    s32 n;

    node = D_FFFFF824;
    camera_set_current(*(s32 *)arg0);
    list.count = 0;

    while (node != NULL) {
        u32 flags = *(u32 *)(node + 0x0C);
        if ((flags & 0x400) == 0) {
            u8 *sub_ptr = *(u8 **)(node + 0x110);
            u8 *ctx = *(u8 **)arg0;
            s32 valid = 0;

            if (sub_ptr == NULL || (*((u8 *)arg0 + ((u32)sub_ptr[0x0A] << 3) + 8) & 2) != 0) {
                /* VU0 macro: transform node position (+0xE0) by matrix at ctx+0x180 */
                ps2_vmul_mat4x4_v4(transformed_pos, (const f32 *)(ctx + 0x180), (const f32 *)(node + 0x0E0));

                if ((u8)frustum_test_sphere(transformed_pos, ctx, 0, *(f32 *)(node + 0xD4)) != 1) {
                    diff_dist = transformed_pos[2] - *(f32 *)(node + 0xD8);
                    valid = 1;
                }
            }

            if (valid && list.count < 500) {
                ItemEntry *e = &list.entries[list.count];
                e->item = node;
                e->dist = diff_dist;
                list.ptrs[list.count] = e;
                list.count++;
            }
        }
        node = *(u8 **)node;
    }

    fx_emitters_cull_visible((void *)&list, arg0);
    fx_sort_draw_list((void *)&list, 0, list.count - 1);

    n = list.count;
    for (i = 0; i < n; i++) {
        fx_obj_render(*(void **)list.ptrs[i], arg0, 0);
    }
}
