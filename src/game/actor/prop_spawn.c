/* @orig func_001ADE90 0x001ADE90 */
#include "ps2types.h"

/* Forward declarations of callees */
extern struct ListNode *pool_pop(struct LinkedList *list);
extern s32 math_rand_next_a(void);
extern void util_mem_copy(u8 *dst, const u8 *src, s32 size);
extern void math_euler_to_matrix(f32 a0, f32 a1, f32 a2, u8 *a3);
extern void track_light_grid_sample(u8 *obj, u8 *colorSrc, void **adjacentObjs);
extern void render_obj_build_light_mtx(u8 *obj);
extern void track_light_state_init(u8 *obj);
extern f32 track_query_ground(u16 **pLastPoly, f32 *pos, f32 *outNormal);
extern s32 track_find_nearest_sector(f32 *pos);
extern void render_obj_init(u8 *obj, u32 sub, u32 flags);
extern f32 prop_decode_scale(s16 val);
extern f32 prop_decode_angle(s16 val);

/* Address-named globals */
extern struct LinkedList *D_001F3AEC;
extern u8 D_001F2390[];
extern u8 *D_001F36E0;
extern u8 *D_001F36E4;
extern u8 *D_001F36E8;
extern u8 *D_001F36EC[];

/*
 * func_001ADE90:
 * Initializes and links an object/entity node into the spatial/scene grid.
 * Translates transform, scale, bounding box, and randomized color/parameter vectors.
 */
void prop_spawn(s16 *param_1, u32 param_2, u8 *param_3)
{
    u8 *node;
    f32 scaleX, scaleY, scaleZ;
    f32 maxScale;
    f32 halfW, halfH;
    f32 groundH;
    s32 gridIdx;
    s32 i;
    u32 stackVal;
    f32 minVec[4];
    f32 maxVec[4];
    f32 randVec[4];
    f32 *pos;
    f32 *bounds;
    f32 *vec;

    node = (u8 *)pool_pop(D_001F3AEC);
    if (node == NULL) {
        return;
    }

    if (param_3 != NULL) {
        param_2 = *(u32 *)(param_3 + 0x14);
    }
    *(u8 **)(node + 0x170) = param_3;
    render_obj_init(node + 0xa0, param_2, 0);

    *(f32 *)(node + 0x168) = ((f32)param_1[0x1e] * 0.001953125f) / 1200.0f;
    *(u32 *)(node + 0x16c) = 0;
    *(s16 *)(node + 0x182) = param_1[0];
    node[0x161] = *(u8 *)(param_1 + 0x16);

    scaleX = prop_decode_scale(param_1[0xf]);
    *(f32 *)(node + 0x14c) = scaleX;
    scaleY = prop_decode_scale(param_1[0x10]);
    *(f32 *)(node + 0x150) = scaleY;
    scaleZ = prop_decode_scale(param_1[0x11]);
    *(f32 *)(node + 0x154) = scaleZ;

    if (node[0x161] & 1) {
        *(f32 *)(node + 0x14c) = -*(f32 *)(node + 0x14c);
    }

    *(u8 **)(node + 0x114) = node;
    track_light_state_init(*(u8 **)(node + 0x114));

    if (scaleY < scaleZ) {
        scaleY = scaleZ;
    }
    if (scaleY < scaleX) {
        scaleY = scaleX;
    }

    *(u32 *)(node + 0x118) |= 2;
    *(f32 *)(node + 0x10c) = scaleY;

    *(f32 *)(node + 0x140) = prop_decode_angle(param_1[10]);
    *(f32 *)(node + 0x144) = prop_decode_angle(param_1[11]);
    *(f32 *)(node + 0x148) = prop_decode_angle(param_1[12]);

    pos = (f32 *)(node + 0xd0);
    if (param_1[0x12] != 0 && param_1[0x13] != 0) {
        halfW = (f32)param_1[0x12] * 0.0625f * 0.5f;
        halfH = (f32)param_1[0x13] * 0.0625f * 0.5f;
        pos[0] = *(f32 *)&param_1[4] + (f32)param_1[0x14] * 0.0625f;
        pos[1] = *(f32 *)&param_1[6];
        pos[2] = *(f32 *)&param_1[8] + (f32)param_1[0x15] * 0.0625f;

        bounds = (f32 *)(node + 0x130);
        bounds[0] = *(f32 *)&param_1[4] - halfW;
        bounds[2] = *(f32 *)&param_1[4] + halfW;
        bounds[1] = *(f32 *)&param_1[8] - halfH;
        bounds[3] = *(f32 *)&param_1[8] + halfH;

        *(u8 **)(node + 0x174) = D_001F36E8;
        D_001F36E8 = node;
        *(s16 *)(node + 0x180) = -1;
    } else {
        pos[0] = *(f32 *)&param_1[4];
        pos[1] = *(f32 *)&param_1[6];
        pos[2] = *(f32 *)&param_1[8];
        gridIdx = track_find_nearest_sector(pos);
        *(u8 **)(node + 0x174) = D_001F36EC[gridIdx];
        D_001F36EC[gridIdx] = node;
        *(s16 *)(node + 0x180) = (s16)gridIdx;
    }

    stackVal = 0;
    groundH = track_query_ground((u16 **)&stackVal, pos, NULL);
    if (pos[1] == 0.0f && groundH != -65536.0f) {
        u8 *subObj = *(u8 **)(node + 0x110);
        pos[1] = (groundH + *(f32 *)(subObj + 0x44)) - *(f32 *)(subObj + 0x34);
    }

    if (groundH == -65536.0f) {
        util_mem_copy(node, D_001F2390, 0xa0);
    } else {
        track_light_grid_sample(node + 0xa0, (u8 *)stackVal, NULL);
    }

    if (node[0x161] & 4) {
        if (node[0x90] == 1) {
            node[0x90] = 2;
        }
        vec = (f32 *)(node + 0x10);
        vec[0] = -*(f32 *)(node + 0x00);
        vec[1] = -*(f32 *)(node + 0x04);
        vec[2] = -*(f32 *)(node + 0x08);
        vec[3] = -*(f32 *)(node + 0x0c);

        vec = (f32 *)(node + 0x40);
        vec[0] *= 0.7f;
        vec[1] *= 0.7f;
        vec[2] *= 0.7f;
        vec[3] *= 0.7f;

        *(f32 *)(node + 0x50) = *(f32 *)(node + 0x40);
        *(f32 *)(node + 0x54) = *(f32 *)(node + 0x44);
        *(f32 *)(node + 0x58) = *(f32 *)(node + 0x48);
        *(f32 *)(node + 0x5c) = *(f32 *)(node + 0x4c);

        vec = (f32 *)(node + 0x70);
        vec[0] *= 1.75f;
        vec[1] *= 1.75f;
        vec[2] *= 1.75f;
        vec[3] *= 1.75f;
    }

    *(s16 *)(node + 0x164) = param_1[0x17];
    *(s16 *)(node + 0x166) = -1;
    if (param_1[0x17] != 0) {
        *(u8 **)(node + 0x178) = D_001F36E4;
        *(s16 *)(node + 0x164) = param_1[0x17];
        D_001F36E4 = node;
    } else {
        *(u8 **)(node + 0x178) = NULL;
    }

    *(f32 *)(node + 0x158) = (f32)param_1[0x0d] * 0.0625f * 1.454441e-05f;
    *(f32 *)(node + 0x15c) = (f32)param_1[0x0e] * 0.0625f * 0.017453292f;
    node[0x160] = *(u8 *)((u8 *)param_1 + 0x2d);

    if (node[0x160] != 0 || param_3 != NULL) {
        *(u8 **)(node + 0x17c) = D_001F36E0;
        D_001F36E0 = node;
    } else {
        *(u8 **)(node + 0x17c) = NULL;
    }

    math_euler_to_matrix(*(f32 *)(node + 0x140), *(f32 *)(node + 0x148), *(f32 *)(node + 0x144), node + 0xa0);

    vec = (f32 *)(node + 0xa0);
    vec[0] *= *(f32 *)(node + 0x14c);
    vec[1] *= *(f32 *)(node + 0x14c);
    vec[2] *= *(f32 *)(node + 0x14c);
    vec[3] *= *(f32 *)(node + 0x14c);

    vec = (f32 *)(node + 0xb0);
    vec[0] *= *(f32 *)(node + 0x150);
    vec[1] *= *(f32 *)(node + 0x150);
    vec[2] *= *(f32 *)(node + 0x150);
    vec[3] *= *(f32 *)(node + 0x150);

    vec = (f32 *)(node + 0xc0);
    vec[0] *= *(f32 *)(node + 0x154);
    vec[1] *= *(f32 *)(node + 0x154);
    vec[2] *= *(f32 *)(node + 0x154);
    vec[3] *= *(f32 *)(node + 0x154);

    minVec[0] = (f32)param_1[0x18] * 0.000244140625f;
    minVec[1] = (f32)param_1[0x19] * 0.000244140625f;
    minVec[2] = (f32)param_1[0x1a] * 0.000244140625f;
    minVec[3] = 0.0f;

    maxVec[0] = (f32)param_1[0x1b] * 0.000244140625f;
    maxVec[1] = (f32)param_1[0x1c] * 0.000244140625f;
    maxVec[2] = (f32)param_1[0x1d] * 0.000244140625f;
    maxVec[3] = 0.0f;

    for (i = 0; i < 4; i++) {
        u32 rnd = (u32)math_rand_next_a();
        union {
            u32 u;
            f32 f;
        } cvt;
        cvt.u = (rnd & 0x007fffff) | 0x3f800000;
        randVec[i] = minVec[i] + (cvt.f - 1.0f) * (maxVec[i] - minVec[i]);
    }

    for (i = 0; i < 4; i++) {
        f32 *v = (f32 *)(node + 0x40 + i * 0x10);
        v[0] *= randVec[0];
        v[1] *= randVec[1];
        v[2] *= randVec[2];
        v[3] *= randVec[3];
    }
    *(f32 *)(node + 0x7c) = 1.0f;

    if (*(f32 *)(node + 0x14c) != 1.0f || *(f32 *)(node + 0x150) != 1.0f || *(f32 *)(node + 0x154) != 1.0f) {
        node[0x93] = 1;
        *(f32 *)(node + 0x80) = 1.0f / *(f32 *)(node + 0x14c);
        *(f32 *)(node + 0x84) = 1.0f / *(f32 *)(node + 0x150);
        *(f32 *)(node + 0x88) = 1.0f / *(f32 *)(node + 0x154);
    }

    if (node[0x160] == 0) {
        render_obj_build_light_mtx(node + 0xa0);
    }
}
