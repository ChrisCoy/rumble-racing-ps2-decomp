/* @orig func_00181A50 0x00181A50 */
#include "ps2types.h"

struct TargetObj {
    u8 pad0[0x40];
    f32 vec[4];        /* 0x40..0x4C */
    u8 pad4c[0x84];
    u32 flags_d4;      /* 0xd4 */
    u8 padD8[0x14];
    u32 obj_ec;        /* 0xec */
    struct SubObj *sub_f0; /* 0xf0 */
    u8 *buf_f4;        /* 0xf4 */
    f32 val_f8;        /* 0xf8 */
    s16 index_fc;      /* 0xfc */
    s16 index_fe;      /* 0xfe */
    u32 val_100;       /* 0x100 */
};

struct SubObj {
    u8 pad0[0x28];
    u8 pad28;          /* 0x28 */
    u8 pad29[0x17];
    u8 vec_40[0x68];   /* 0x40 */
    u32 val_a8;        /* 0xa8 */
    u8 padAC[0x1C];
    u8 val_c8;         /* 0xc8 */
    u8 padC9[0x4B];
    f32 val_114;       /* 0x114 */
};

struct Param2 {
    u8 pad0[8];
    struct SubObjRef *ref; /* 0x08 */
};

struct SubObjRef {
    u8 pad0[0x28];
    struct SubObj *sub; /* 0x28 */
};

struct Node {
    u32 val;
};

extern s32 actor_base_dispatch(u32 cmd, struct TargetObj *obj, void *arg3, s32 flag); /* func_0016D0A0 */
extern s16 track_ai_find_nearest_node(void *ptr, s32 mode); /* func_00175000 */
extern s16 actor_hazard_pick_next_node(u8 *buf, s16 index); /* func_00181980 */
extern struct Node *res_find(s32 key1, s32 key2); /* func_00127C90 */
extern void *fx_vortex_create(void *param1, u8 param2, u128 *param3); /* func_001705A0 */

extern u8 *D_001F2740;
extern s32 D_001F28F4;
extern s32 D_001F28F8;

u32 actor_hazard_init(struct TargetObj *obj, struct Param2 *param2, u32 param3)
{
    struct SubObj *sub;
    u8 *buf;
    s16 idx;
    struct Node *n1;
    struct Node *n2;
    u32 *src;

    actor_base_dispatch(2, obj, param2, param3);

    obj->flags_d4 |= 2;
    obj->val_100 = 0x8ca0;

    buf = D_001F2740;
    obj->buf_f4 = buf;

    sub = param2->ref->sub;
    obj->sub_f0 = sub;
    obj->val_f8 = sub->val_114;

    idx = track_ai_find_nearest_node(&sub->vec_40, 1);
    obj->index_fc = idx;

    idx = actor_hazard_pick_next_node(obj->buf_f4, obj->index_fc);
    obj->index_fc = idx;

    obj->index_fe = actor_hazard_pick_next_node(obj->buf_f4, idx);

    src = (u32 *)(obj->buf_f4 + (s32)obj->index_fc * 0x20 + 4);
    *(u128 *)&obj->vec[0] = *(u128 *)src;
    obj->vec[3] = 1.0f;

    obj->flags_d4 |= 0x30;

    n1 = res_find(0x6f336420, 0x1390);
    n2 = res_find(0x6f336420, 0x1390);

    (void)n1;
    (void)n2;
    obj->obj_ec = (u32)fx_vortex_create((void *)obj->sub_f0->val_a8, obj->sub_f0->val_c8, (u128 *)&obj->vec[0]);

    D_001F28F4++;
    D_001F28F8++;
    return 0;
}
