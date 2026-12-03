/* @orig func_0016A4B0 0x0016A4B0 */
#include "ps2types.h"

/*
 * func_0016A4B0
 *
 * Matrix and lighting / view transform update function.
 * Updates transform matrices and flags in the global render/lighting state struct.
 */

typedef struct Matrix4x4 {
    f32 m[4][4];
} Matrix4x4;

typedef struct LightObj {
    Matrix4x4 local_matrix;    /* 0x00 - 0x3F */
    Matrix4x4 light_matrix;    /* 0x40 - 0x7F */
    f32 scale[3];              /* 0x80 - 0x8B */
    u8 pad_8C[4];              /* 0x8C - 0x8F */
    s8 num_lights;             /* 0x90 */
    s8 active_flag;            /* 0x91 */
    s8 pad_92;                 /* 0x92 */
    s8 has_scale;              /* 0x93 */
} LightObj;

typedef struct RenderContext {
    u8 pad0[0x140];
    Matrix4x4 mtx_140;         /* 0x140 */
    u8 pad1[0x180 - 0x180];
    u8 flag_180;               /* 0x180 */
    u8 pad2[0xF];
    Matrix4x4 mtx_190;         /* 0x190 */
    u8 flag_1D0;               /* 0x1D0 */
    u8 pad3[0x600 - 0x1D1];
    u64 flags_600;             /* 0x600 */
} RenderContext;

extern RenderContext *g_render_state; /* D_001E9BA0 */

/* Args (EABI): $f12 = w of the translation row, $a0 = camera object (its +0x2F0 vector is
 * the camera offset), $a1 = view matrix, $a2 = light object, $a3 = apply-view flag. */
void render_apply_lighting(f32 param_f12, u8 *camera, Matrix4x4 *view_mtx, LightObj *light, s32 apply_view) {
    RenderContext *ctx;

    if (light->active_flag == 1) {
        Matrix4x4 local_rot;
        Matrix4x4 final_mtx;
        Matrix4x4 *src_mtx;

        /* vmulx/vmuly/vmulz: both passes scale whole rows (row r by scale[r]); the other order rounds differently */
        if (light->has_scale != 0) {
            local_rot.m[0][0] = view_mtx->m[0][0] * light->scale[0];
            local_rot.m[0][1] = view_mtx->m[0][1] * light->scale[0];
            local_rot.m[0][2] = view_mtx->m[0][2] * light->scale[0];

            local_rot.m[1][0] = view_mtx->m[1][0] * light->scale[1];
            local_rot.m[1][1] = view_mtx->m[1][1] * light->scale[1];
            local_rot.m[1][2] = view_mtx->m[1][2] * light->scale[1];

            local_rot.m[2][0] = view_mtx->m[2][0] * light->scale[2];
            local_rot.m[2][1] = view_mtx->m[2][1] * light->scale[2];
            local_rot.m[2][2] = view_mtx->m[2][2] * light->scale[2];
            src_mtx = &local_rot;
        } else {
            src_mtx = view_mtx;
        }

        /* Transpose the 3x3 rotation component */
        Matrix4x4 transposed;
        transposed.m[0][0] = src_mtx->m[0][0];
        transposed.m[0][1] = src_mtx->m[1][0];
        transposed.m[0][2] = src_mtx->m[2][0];

        transposed.m[1][0] = src_mtx->m[0][1];
        transposed.m[1][1] = src_mtx->m[1][1];
        transposed.m[1][2] = src_mtx->m[2][1];

        transposed.m[2][0] = src_mtx->m[0][2];
        transposed.m[2][1] = src_mtx->m[1][2];
        transposed.m[2][2] = src_mtx->m[2][2];

        if (light->has_scale != 0) {
            transposed.m[0][0] *= light->scale[0];
            transposed.m[0][1] *= light->scale[0];
            transposed.m[0][2] *= light->scale[0];

            transposed.m[1][0] *= light->scale[1];
            transposed.m[1][1] *= light->scale[1];
            transposed.m[1][2] *= light->scale[1];

            transposed.m[2][0] *= light->scale[2];
            transposed.m[2][1] *= light->scale[2];
            transposed.m[2][2] *= light->scale[2];
        }

        /* Multiply local light directions by transposed matrix */
        final_mtx.m[0][0] = 0.0f;
        final_mtx.m[0][1] = 0.0f;
        final_mtx.m[0][2] = 0.0f;
        final_mtx.m[0][3] = 0.0f;

        final_mtx.m[1][0] = 0.0f;
        final_mtx.m[1][1] = 0.0f;
        final_mtx.m[1][2] = 0.0f;
        final_mtx.m[1][3] = 0.0f;

        final_mtx.m[2][0] = 0.0f;
        final_mtx.m[2][1] = 0.0f;
        final_mtx.m[2][2] = 0.0f;
        final_mtx.m[2][3] = 0.0f;

        final_mtx.m[3][0] = 0.0f;
        final_mtx.m[3][1] = 0.0f;
        final_mtx.m[3][2] = 0.0f;
        final_mtx.m[3][3] = 1.0f;

        /* Row 0 from light->local_matrix row 0 */
        final_mtx.m[0][0] = transposed.m[0][0] * light->local_matrix.m[0][0] +
                            transposed.m[1][0] * light->local_matrix.m[0][1] +
                            transposed.m[2][0] * light->local_matrix.m[0][2];
        final_mtx.m[1][0] = transposed.m[0][1] * light->local_matrix.m[0][0] +
                            transposed.m[1][1] * light->local_matrix.m[0][1] +
                            transposed.m[2][1] * light->local_matrix.m[0][2];
        final_mtx.m[2][0] = transposed.m[0][2] * light->local_matrix.m[0][0] +
                            transposed.m[1][2] * light->local_matrix.m[0][1] +
                            transposed.m[2][2] * light->local_matrix.m[0][2];

        if (light->num_lights >= 2) {
            final_mtx.m[0][1] = transposed.m[0][0] * light->local_matrix.m[1][0] +
                                transposed.m[1][0] * light->local_matrix.m[1][1] +
                                transposed.m[2][0] * light->local_matrix.m[1][2];
            final_mtx.m[1][1] = transposed.m[0][1] * light->local_matrix.m[1][0] +
                                transposed.m[1][1] * light->local_matrix.m[1][1] +
                                transposed.m[2][1] * light->local_matrix.m[1][2];
            final_mtx.m[2][1] = transposed.m[0][2] * light->local_matrix.m[1][0] +
                                transposed.m[1][2] * light->local_matrix.m[1][1] +
                                transposed.m[2][2] * light->local_matrix.m[1][2];

            if (light->num_lights >= 3) {
                final_mtx.m[0][2] = transposed.m[0][0] * light->local_matrix.m[2][0] +
                                    transposed.m[1][0] * light->local_matrix.m[2][1] +
                                    transposed.m[2][0] * light->local_matrix.m[2][2];
                final_mtx.m[1][2] = transposed.m[0][1] * light->local_matrix.m[2][0] +
                                    transposed.m[1][1] * light->local_matrix.m[2][1] +
                                    transposed.m[2][1] * light->local_matrix.m[2][2];
                final_mtx.m[2][2] = transposed.m[0][2] * light->local_matrix.m[2][0] +
                                    transposed.m[1][2] * light->local_matrix.m[2][1] +
                                    transposed.m[2][2] * light->local_matrix.m[2][2];
            }
        }

        if (apply_view != 0) {
            f32 eye_pos[4];
            f32 neg_eye[4];
            eye_pos[0] = transposed.m[0][0] * view_mtx->m[3][0] +
                         transposed.m[1][0] * view_mtx->m[3][1] +
                         transposed.m[2][0] * view_mtx->m[3][2];
            eye_pos[1] = transposed.m[0][1] * view_mtx->m[3][0] +
                         transposed.m[1][1] * view_mtx->m[3][1] +
                         transposed.m[2][1] * view_mtx->m[3][2];
            eye_pos[2] = transposed.m[0][2] * view_mtx->m[3][0] +
                         transposed.m[1][2] * view_mtx->m[3][1] +
                         transposed.m[2][2] * view_mtx->m[3][2];
            eye_pos[3] = view_mtx->m[3][3];

            neg_eye[0] = -eye_pos[0];
            neg_eye[1] = -eye_pos[1];
            neg_eye[2] = -eye_pos[2];
            neg_eye[3] = eye_pos[3];

            /* 0016A70C..0016A718: vmulax + vmadday + vmaddaz + vmaddw (neg_eye * cam_offset[3]) */
            f32 *cam_offset = (f32 *)(camera + 0x2F0);
            final_mtx.m[3][0] = transposed.m[0][0] * cam_offset[0] +
                                transposed.m[1][0] * cam_offset[1] +
                                transposed.m[2][0] * cam_offset[2] + neg_eye[0] * cam_offset[3];
            final_mtx.m[3][1] = transposed.m[0][1] * cam_offset[0] +
                                transposed.m[1][1] * cam_offset[1] +
                                transposed.m[2][1] * cam_offset[2] + neg_eye[1] * cam_offset[3];
            final_mtx.m[3][2] = transposed.m[0][2] * cam_offset[0] +
                                transposed.m[1][2] * cam_offset[1] +
                                transposed.m[2][2] * cam_offset[2] + neg_eye[2] * cam_offset[3];
            final_mtx.m[3][3] = param_f12;
        }

        ctx = g_render_state;
        ctx->mtx_140 = final_mtx;
        ctx->flags_600 |= 0x10;
        if (ctx->flag_180 != 1) {
            ctx->flag_180 = 1;
            ctx->flags_600 |= 0x10;
        }
    } else {
        ctx = g_render_state;
        if (light == NULL) {
            /* Identity matrix */
            ctx->mtx_140.m[0][0] = 1.0f; ctx->mtx_140.m[0][1] = 0.0f; ctx->mtx_140.m[0][2] = 0.0f; ctx->mtx_140.m[0][3] = 0.0f;
            ctx->mtx_140.m[1][0] = 0.0f; ctx->mtx_140.m[1][1] = 1.0f; ctx->mtx_140.m[1][2] = 0.0f; ctx->mtx_140.m[1][3] = 0.0f;
            ctx->mtx_140.m[2][0] = 0.0f; ctx->mtx_140.m[2][1] = 0.0f; ctx->mtx_140.m[2][2] = 1.0f; ctx->mtx_140.m[2][3] = 0.0f;
            ctx->mtx_140.m[3][0] = 0.0f; ctx->mtx_140.m[3][1] = 0.0f; ctx->mtx_140.m[3][2] = 0.0f; ctx->mtx_140.m[3][3] = 1.0f;
        } else {
            ctx->mtx_140 = light->local_matrix;
        }
        ctx->flags_600 |= 0x10;
        if (ctx->flag_180 != 1) {
            ctx->flag_180 = 1;
            ctx->flags_600 |= 0x10;
        }
    }

    ctx = g_render_state;
    if (&light->light_matrix == NULL) {
        /* Identity matrix */
        ctx->mtx_190.m[0][0] = 1.0f; ctx->mtx_190.m[0][1] = 0.0f; ctx->mtx_190.m[0][2] = 0.0f; ctx->mtx_190.m[0][3] = 0.0f;
        ctx->mtx_190.m[1][0] = 0.0f; ctx->mtx_190.m[1][1] = 1.0f; ctx->mtx_190.m[1][2] = 0.0f; ctx->mtx_190.m[1][3] = 0.0f;
        ctx->mtx_190.m[2][0] = 0.0f; ctx->mtx_190.m[2][1] = 0.0f; ctx->mtx_190.m[2][2] = 1.0f; ctx->mtx_190.m[2][3] = 0.0f;
        ctx->mtx_190.m[3][0] = 0.0f; ctx->mtx_190.m[3][1] = 0.0f; ctx->mtx_190.m[3][2] = 0.0f; ctx->mtx_190.m[3][3] = 1.0f;
    } else {
        ctx->mtx_190 = light->light_matrix;
    }

    ctx->flags_600 |= 0x20;
    if (ctx->flag_1D0 != 1) {
        ctx->flag_1D0 = 1;
        ctx->flags_600 |= 0x20;
    }
}
