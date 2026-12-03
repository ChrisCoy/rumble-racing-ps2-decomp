/* @orig func_001C71D0 0x001C71D0 */
#include "ps2types.h"

/*
 * func_001C71D0
 *
 * Configures a 3D trophy/icon display object, lighting, camera position,
 * rotation, and draws it via func_00168350.
 */

struct Node {
    u32 data[1];
};

extern struct Node *res_find(s32 key1, s32 key2); /* func_00127C90 */
extern void render_obj_init(void *obj, u32 key, u32 flags); /* func_00168230 */
extern void scene_select_view(s32 index); /* func_0016B0F0 */
extern void scene_set_camera_and_lod(void *handle); /* func_0016B790 */
extern void frontend_cam_set_pos(void *handle, f32 *pos, s32 notify); /* func_001C5120 */
extern void camera_set_rotation(f32 f12, f32 f13, f32 f14, void *handle, s32 mode); /* func_00154A30 */
extern void math_euler_to_matrix(f32 rx, f32 ry, f32 rz, void *out); /* func_00121780 */
extern void render_obj_draw_with_fx(void *obj, void *handle); /* func_00168350 */

void frontend_draw_3d_icon(s32 param_1, s32 param_2, f32 offsetX, f32 offsetY) {
    struct Node *node;
    u8 *gpObj;
    void *obj8e0;
    void *objD8;
    f32 pos[4] __attribute__((aligned(16)));
    f32 (*mat)[4];
    f32 *lut;
    f32 angle;
    u32 rotMod;
    s32 i;

    node = res_find(0x6F336420, param_2 + param_1 * 2 + 1000);

    gpObj = (u8 *)GP32(0x120C);
    obj8e0 = *(void **)(gpObj + 0x8E0);

    render_obj_init(obj8e0, node->data[0], 0);

    gpObj = (u8 *)GP32(0x120C);
    obj8e0 = *(void **)(gpObj + 0x8E0);
    *(void **)((u8 *)obj8e0 + 0x74) = (void *)&GP32(0x35A0);

    for (i = 0; i < 16; i++) {
        ((u32 *)&GP32(0x35A0))[i] = 0;
    }

    lut = (f32 *)GP32(0x954);
    GPF32(0x35A0) = lut[2048];
    GPF32(0x35A4) = lut[2048];
    GPF32(0x35A8) = lut[2048];

    GP32(0x35DC) = 0x3F800000;
    GP8(0x3630) = 1;
    GP8(0x3631) = 1;

    GP32(0x35E0) = 0x3FA66666; /* 1.3f */
    GP32(0x35E4) = 0x3FA66666;
    GP32(0x35E8) = 0x3FF9999A; /* 1.95f */
    GP32(0x35EC) = 0x3F800000;

    for (i = 0; i < 8; i++) {
        ((u32 *)&GP32(0x35F0))[i] = 0;
    }

    GP32(0x3610) = 0x3DCCCCCD; /* 0.1f */
    GP32(0x3614) = 0x3DCCCCCD;
    GP32(0x3618) = 0x3DCCCCCD;
    GP32(0x361C) = 0x3F800000;

    gpObj = (u8 *)GP32(0x120C);
    mat = (f32 (*)[4])*(void **)(gpObj + 0x8E0);
    mat[0][0] = 1.0f; mat[0][1] = 0.0f; mat[0][2] = 0.0f; mat[0][3] = 0.0f;
    mat[1][0] = 0.0f; mat[1][1] = 1.0f; mat[1][2] = 0.0f; mat[1][3] = 0.0f;
    mat[2][0] = 0.0f; mat[2][1] = 0.0f; mat[2][2] = 1.0f; mat[2][3] = 0.0f;
    mat[3][0] = 0.0f; mat[3][1] = 0.0f; mat[3][2] = 0.0f; mat[3][3] = 1.0f;

    scene_select_view(0);

    gpObj = (u8 *)GP32(0x120C);
    objD8 = *(void **)(gpObj + 0xD8);
    scene_set_camera_and_lod(objD8);

    gpObj = (u8 *)GP32(0x120C);
    obj8e0 = *(void **)(gpObj + 0x8E0);
    pos[0] = *(f32 *)((u8 *)obj8e0 + 0x30);
    pos[1] = *(f32 *)((u8 *)obj8e0 + 0x34);
    pos[2] = *(f32 *)((u8 *)obj8e0 + 0x38);
    pos[3] = *(f32 *)((u8 *)obj8e0 + 0x3C);

    pos[0] = pos[0] + offsetX;
    pos[1] = pos[1] + ((1.35f + 0.00005f * (f32)*(s32 *)(gpObj + 0x8E8)) + offsetY);
    pos[2] = pos[2] + (-2.3f - 0.0002f * (f32)*(s32 *)(gpObj + 0x8E8));

    frontend_cam_set_pos(*(void **)(gpObj + 0xD8), pos, 0);

    gpObj = (u8 *)GP32(0x120C);
    camera_set_rotation(0.0f, 0.5f, 0.0f, *(void **)(gpObj + 0xD8), 1);

    gpObj = (u8 *)GP32(0x120C);
    rotMod = *(u32 *)(gpObj + 0xE0) % 360U;
    angle = 0.017453292f * (f32)rotMod;

    math_euler_to_matrix(angle, 0.0f, 0.0f, *(void **)(gpObj + 0x8E0));

    gpObj = (u8 *)GP32(0x120C);
    obj8e0 = *(void **)(gpObj + 0x8E0);
    *(f32 *)((u8 *)obj8e0 + 0x3C) = 1.18f;

    gpObj = (u8 *)GP32(0x120C);
    render_obj_draw_with_fx(*(void **)(gpObj + 0x8E0), *(void **)(gpObj + 0xD8));

    gpObj = (u8 *)GP32(0x120C);
    obj8e0 = *(void **)(gpObj + 0x8E0);
    *(f32 *)((u8 *)obj8e0 + 0x3C) = 1.0f;
}
