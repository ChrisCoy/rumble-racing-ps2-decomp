/* @orig func_001C74D0 0x001C74D0 */
#include "ps2types.h"

/* Callee declarations */
extern void car_submit_visual_mesh(void *param_1);
extern void scene_select_view(s32 param_1);
extern void scene_render_draw_list(void);
extern void frontend_cam_update(s32 param_1, s32 param_2, s32 param_3);

/* Global variables */
extern s32 D_001ED9B4;
extern u8 *D_001F28FC;
extern f32 D_001F4BF0[];
extern f32 D_001F4C30;
extern f32 D_001F4C34;
extern f32 D_001F4C38;
extern f32 D_001F4C60;
extern f32 D_001F4C64;
extern f32 D_001F4C68;

/**
 * Normalizes a vector using VU0 macro instructions inline, or triggers camera/player setup.
 */
static inline void normalize_vector_inline(f32 *v) {
    f32 len2 = v[0] * v[0] + v[1] * v[1] + v[2] * v[2] + v[3] * v[3];
    if (len2 > 0.0f) {
        f32 inv = 1.0f / sqrtf(len2);
        v[0] *= inv;
        v[1] *= inv;
        v[2] *= inv;
        v[3] *= inv;
    }
}

/**
 * Updates actor / player camera and state flags across active player slots.
 */
void frontend_render_car_preview(s32 playerId, s32 param_2, s32 mode) {
    s32 count = 1;

    if (playerId == 0 && D_001ED9B4 > 1) {
        count = D_001ED9B4;
    }

    while (count != 0) {
        u8 *actor = *(u8 **)(D_001F28FC + 0x780 + (playerId * 4));
        if (actor == NULL) {
            break;
        }

        if (mode != 0) {
            frontend_cam_update(playerId, param_2, 2);

            if (D_001ED9B4 < 2) {
                scene_select_view(playerId);
            } else {
                scene_select_view(0);
            }

            {
                u8 *comp = *(u8 **)(actor + 0x14);
                u8 *inner = *(u8 **)comp;
                *(u32 *)(inner + 0x78) |= 1;
            }

            car_submit_visual_mesh(*(void **)(D_001F28FC + 0x780 + (playerId * 4)));

            {
                u8 *comp = *(u8 **)(*(u8 **)(D_001F28FC + 0x780 + (playerId * 4)) + 0x14);
                u8 *inner = *(u8 **)comp;
                *(u32 *)(inner + 0x78) |= 1;
            }

            scene_render_draw_list();
            frontend_cam_update(playerId, param_2, 0);
        } else {
            if (D_001ED9B4 < 2) {
                scene_select_view(playerId);
            } else {
                scene_select_view(0);
            }

            D_001F4BF0[0] = 1.0f;
            D_001F4BF0[1] = 1.0f;
            D_001F4BF0[2] = 1.0f;

            normalize_vector_inline(D_001F4BF0);

            D_001F4C30 = 0.9f;
            D_001F4C34 = 0.9f;
            D_001F4C38 = 0.7f;

            D_001F4C60 = 0.35f;
            D_001F4C64 = 0.35f;
            D_001F4C68 = 0.35f;

            *(f32 **)(*(u8 **)(actor + 0xa08) + 0x84) = D_001F4BF0;

            car_submit_visual_mesh(*(void **)(D_001F28FC + 0x780 + (playerId * 4)));
            scene_render_draw_list();
        }

        count--;
        playerId++;
    }
}
