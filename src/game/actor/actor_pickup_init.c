/* @orig func_001808E0 0x001808E0 */
#include "ps2types.h"

/* Forward declarations of types */
struct Node;
struct VehicleData;

/* Callee prototypes */
extern struct Node *res_find(s32 key1, s32 key2); /* func_00127C90 */
extern struct Node *res_find_node(s32 key1, s32 key2); /* func_00127CE0 */
extern void car_fx_state_init(struct VehicleData *obj); /* func_00135D20 */
extern void render_obj_init(void *obj, void *sub, u32 flags); /* func_00168230 */
extern void actor_base_dispatch(s32 a0, void *a1, void *a2, void *a3); /* func_0016D0A0 */

/*
 * func_001808E0:
 * Updates vehicle/object transformation matrices, sets initial flags/counters,
 * and calls subroutines to resolve model hierarchy and node data.
 */
s32 actor_pickup_init(u8 *obj, void **param2, void *param3)
{
    struct Node *node;
    u8 *data8;

    *(struct Node **)(*(u8 **)((u8 *)param2 + 4) + 8) = res_find(0x6F336420, 0x1393);
    data8 = (u8 *)param2[2];

    actor_base_dispatch(2, obj, param2, param3);

    *(u16 *)(obj + 0xF0) = *(u16 *)(data8 + 0x26);
    *(s32 *)(obj + 0xEC) = -1;
    *(s32 *)(obj + 0xF4) = 0;
    *(s16 *)(obj + 0xF2) = *(s16 *)(obj + 0xCC);

    if (*(f32 *)(data8 + 0xC) == 0.0f) {
        *(f32 *)(obj + 0x44) += 0.15625f;

        /* COP2/VU0 matrix multiplication:
         * Vector transformation with matrix at obj + 0x10 and vector from obj->target + 0x50,
         * storing result to obj + 0x50.
         */
        ps2_vmul_mat4x4_v4((f32 *)(obj + 0x50), (const f32 *)(obj + 0x10), (const f32 *)(*(const u8 **)(obj + 0x80) + 0x50));
    }

    node = res_find_node(0x6F336420, 0x1394);
    if (node != 0) {
        render_obj_init(obj + 0x110, (void *)*(u32 *)node, 0);

        *(u32 *)(obj + 0x140) = *(u32 *)(obj + 0x40);
        *(u32 *)(obj + 0x144) = *(u32 *)(obj + 0x44);
        *(u32 *)(obj + 0x148) = *(u32 *)(obj + 0x48);
        *(u32 *)(obj + 0x14C) = *(u32 *)(obj + 0x4C);

        /* COP2/VU0 matrix multiplication:
         * Vector transformation with matrix at obj + 0x110 and vector from obj->target + 0x50,
         * storing result to obj + 0x150.
         */
        ps2_vmul_mat4x4_v4((f32 *)(obj + 0x150), (const f32 *)(obj + 0x110), (const f32 *)(*(const u8 **)(obj + 0x180) + 0x50));

        *(u32 *)(obj + 0x1A0) = 0;
        *(u32 *)(obj + 0x1A4) = 0;
    } else {
        *(u32 *)(obj + 0x180) = 0;
    }

    car_fx_state_init((struct VehicleData *)obj);
    return 0;
}
