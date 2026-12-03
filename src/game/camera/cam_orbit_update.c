/* @orig func_0015BC70 0x0015BC70 */
#include "ps2types.h"

extern s32 cam_resolve_world_collision(f32 arg0, void *ctx, void *target_pos, s32 flag); /* func_001573D0 */
extern void cam_orbit_select_slot_2(void *arg0); /* func_0015A5E0 */
extern void camera_build_lookat_basis(void *arg0, void *arg1, void *arg2); /* func_001553E0 */

struct Struct_5B4 {
    u8 pad[0x1c];
    u32 flags;
};

struct Struct_5B8 {
    f32 m[4][4];
};

struct Vector128 {
    u32 w[4];
};

struct ObjectState {
    void *target;          /* 0x00 */
    u8 pad04[0x0c];
    f32 val10;             /* 0x10 */
    f32 val14;             /* 0x14 */
    f32 val18;             /* 0x18 */
    f32 val1C;             /* 0x1C */
    u8 pad20[0x10];
    struct Vector128 v30;  /* 0x30 */
    u32 index;             /* 0x40 */
    u8 pad44[0x40];
    f32 scale;             /* 0x84 */
    f32 angle;             /* 0x88 */
    u8 pad8C[0x04];
    f32 speed;             /* 0x90 */
};

void cam_orbit_update(struct ObjectState *state, void *param2, f32 dt) {
    struct Struct_5B4 **arr5b4 = (struct Struct_5B4 **)(ps2_gp + 0x5b4);
    struct Struct_5B8 **arr5b8 = (struct Struct_5B8 **)(ps2_gp + 0x5b8);
    struct Vector128  **arr5bc = (struct Vector128  **)(ps2_gp + 0x5bc);

    if (state->target == NULL || arr5b8[state->index * 5] == NULL) {
        state->v30.w[0] = 0;
        state->v30.w[1] = 0;
        state->v30.w[2] = 0;
        state->v30.w[3] = 0;
    } else {
        const f32 *trig = (const f32 *)GP32(0x954);
        u32 idx = (u32)(state->angle * 2607.5945f);
        f32 s = trig[idx & 0x3fff];
        f32 c = trig[(idx + 0x1000) & 0x3fff];
        f32 v[4];
        struct Struct_5B8 *mat = arr5b8[state->index * 5];

        v[0] = s * state->scale;
        v[1] = 0.3125f;
        v[2] = c * state->scale * 0.75f;
        v[3] = 1.0f;

        state->angle += state->speed * dt;

        {
            f32 *res = (f32 *)((u8 *)state->target + 0x2f0);
            s32 i;
            for (i = 0; i < 4; i++) {
                res[i] = mat->m[0][i] * v[0] +
                         mat->m[1][i] * v[1] +
                         mat->m[2][i] * v[2] +
                         mat->m[3][i] * v[3];
            }
        }

        if (cam_resolve_world_collision(0.09375f, state, (u8 *)mat + 0x30, 1) != 0) {
            cam_orbit_select_slot_2(param2);
        }

        {
            u8 *target = (u8 *)state->target;
            void *sub = *(void **)(target + 0x5d4);
            if ((sub != NULL && *(s32 *)((u8 *)sub + 0xf0) != 0) ||
                (arr5b4[state->index * 5]->flags & 0x20000000) != 0) {
                cam_orbit_select_slot_2(param2);
            }
        }

        camera_build_lookat_basis((u8 *)state->target + 0x2f0,
                      (u8 *)arr5b8[state->index * 5] + 0x30,
                      (u8 *)state->target + 0x2c0);

        state->v30 = *arr5bc[state->index * 5];
    }

    state->val14 = state->val10;
    state->val1C = state->val18;
}
