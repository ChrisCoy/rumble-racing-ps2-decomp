/* @orig func_00133980 0x00133980 */
#include "ps2types.h"

extern void camera_set_model_matrix(void *arg0, const f32 *a1); /* func_00154E30 */
extern void gs_quad_batch_begin(void); /* func_001561E0 */
extern void gs_quad_batch_end(void); /* func_00156210 */
extern s32 camera_project_points(f32 f12, void *a0, f32 *verts, f32 *out_proj, s32 count); /* func_00154B90 */
extern void gs_quad_batch_emit_quad(f32 *proj, u32 *uv, u32 r, u32 g, u32 b, u32 a); /* func_001562A0 */

void fx_emitter_render_quads(void *arg0) {
    u8 *s4 = (u8 *)arg0;
    s32 s2 = -2;
    s32 s1, s0;

    if (*(s32 *)(s4 + 0x178) <= 0) {
        return;
    }

    {
        u32 flags = *(u32 *)(s4 + 0x0c);
        if (flags & 0x00020000u) {
            u8 *parent = *(u8 **)(s4 + 0x160);
            if (parent != NULL) {
                if (flags & 0x00080000u) {
                    f32 mat[16] __attribute__((aligned(16)));
                    ps2_vmul_mat4x4(mat, (const f32 *)parent, (const f32 *)(s4 + 0x120));
                    camera_set_model_matrix(NULL, mat);
                } else if (flags & 0x00040000u) {
                    f32 mat[16] __attribute__((aligned(16)));
                    const f32 *p30 = (const f32 *)(parent + 0x30);
                    const f32 *s150 = (const f32 *)(s4 + 0x150);
                    ((u128 *)mat)[0] = ((const u128 *)(s4 + 0x120))[0];
                    ((u128 *)mat)[1] = ((const u128 *)(s4 + 0x120))[1];
                    ((u128 *)mat)[2] = ((const u128 *)(s4 + 0x120))[2];
                    mat[12] = p30[0] + s150[0];
                    mat[13] = p30[1] + s150[1];
                    mat[14] = p30[2] + s150[2];
                    mat[15] = 1.0f;
                    camera_set_model_matrix(NULL, mat);
                } else {
                    camera_set_model_matrix(NULL, (const f32 *)(s4 + 0x120));
                }
            } else {
                camera_set_model_matrix(NULL, (const f32 *)(s4 + 0x120));
            }
        } else {
            camera_set_model_matrix(NULL, NULL);
        }
    }

    s1 = *(s32 *)(s4 + 0x170);
    gs_quad_batch_begin();

    for (s0 = 0; s0 < *(s32 *)(s4 + 0x178); s0++) {
        u8 *s3 = *(u8 **)(s4 + 0x184) + s1 * 272; /* (s1*16 + s1) * 16 */
        if ((*(u32 *)(s3 + 0x34) & 0x04000000u) == 0) {
            s32 mat_id = *(s32 *)(s3 + 0x30);
            if (s2 != mat_id) {
                const u8 *rec = (mat_id >= 0) ? ((const u8 *)0x001E0420u + (mat_id << 7)) : (s4 + 0x10);
                u32 rflags = *(const u32 *)(rec + 4);
                s32 tex_idx = *(const s32 *)(rec + 0);
                const void *qptr = (tex_idx != -1) ? (const void *)(ps2_gp - 31536 + (tex_idx << 6)) : NULL;
                u32 mode;
                if (rflags & 0x80u) mode = 2;
                else if (rflags & 0x1000u) mode = 3;
                else if (rflags & 0x100u) mode = 1;
                else mode = 0;
                ps2_call_00156830(qptr, mode);
                s2 = mat_id;
            }

            {
                u128 uv = *(const u128 *)(ps2_gp - 29680);
                f32 sz = *(f32 *)(s3 + 0x50);
                const f32 *v80 = (const f32 *)(s3 + 0x80);
                const f32 *va0 = (const f32 *)(s3 + 0xa0);
                const f32 *pos = (const f32 *)s3;
                f32 a[4], b[4], sum[4], diff[4];
                f32 quad[4][4] __attribute__((aligned(16)));
                f32 proj[16] __attribute__((aligned(16)));
                s32 j;

                for (j = 0; j < 4; j++) {
                    a[j] = v80[j] * sz;
                    b[j] = va0[j] * sz;
                    sum[j] = a[j] + b[j];
                    diff[j] = a[j] - b[j];
                    quad[0][j] = pos[j] + sum[j];
                    quad[1][j] = pos[j] + diff[j];
                    quad[2][j] = pos[j] - diff[j];
                    quad[3][j] = pos[j] - sum[j];
                }

                if (camera_project_points(0.0f, NULL, &quad[0][0], proj, 4) == 0) {
                    u32 cr = (u32)(s32)(*(f32 *)(s3 + 0x20)) & 0xffu;
                    u32 cg = (u32)(s32)(*(f32 *)(s3 + 0x24)) & 0xffu;
                    u32 cb = (u32)(s32)(*(f32 *)(s3 + 0x28)) & 0xffu;
                    u32 ca = (u32)(s32)(*(f32 *)(s3 + 0x2c)) & 0xffu;
                    gs_quad_batch_emit_quad(proj, (u32 *)&uv, cr, cg, cb, ca);
                }
            }
        }
        s1++;
        if (s1 >= *(s32 *)(s4 + 0x174)) {
            s1 = 0;
        }
    }

    gs_quad_batch_end();
}
