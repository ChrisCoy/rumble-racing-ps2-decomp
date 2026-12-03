/* @orig func_001C6A90 0x001C6A90 */
#include "ps2types.h"

extern void *res_find(s32 key1, s32 key2);
extern void render_obj_init(void *obj, void *sub, u32 flags);
extern void camera_set_fov(void *obj, s32 update, f32 val);
extern void scene_select_view(s32);
extern void scene_set_camera_and_lod(void *);
extern void frontend_cam_update(s32, u8, s32);
extern void camera_rebuild(void *);
extern void render_obj_draw_with_fx(void *, void *);
extern void math_euler_to_matrix(f32, f32, f32, void *);
extern void frontend_cam_set_pos(void *ctx, void *src, s32 notify);
extern void camera_build_lookat_basis(f32 *, f32 *, void *);
extern void camera_set_rotation(f32, f32, f32, void *, s32);

/* The original uses only s0..s4 and $f20..$f25: keep GCC off the rest (callees spill them), and mirror what the
   original keeps in s0..s4 / $f20..$f25 at every call (00121780/00121FA0 spill them into stack rows that
   00168350 later copies out uninitialised). */

register u32 __res_s5 __asm__("$21");
register u32 __res_s6 __asm__("$22");
register u32 __res_s7 __asm__("$23");
register u32 __res_s8 __asm__("$30");
register f32 __res_f26 __asm__("$f26");
register f32 __res_f27 __asm__("$f27");
register f32 __res_f28 __asm__("$f28");
register f32 __res_f29 __asm__("$f29");
register f32 __res_f30 __asm__("$f30");
register f32 __res_f31 __asm__("$f31");

#define PIN() __asm__ volatile("" :: "r"(rs0), "r"(rs1), "r"(rs2), "r"(rs3), "r"(rs4), "f"(f20), "f"(f21), "f"(f22), "f"(f23), "f"(f24), "f"(f25))
#define PC(f) ({ PIN(); f; })

void frontend_render_3d_preview(f32 arg0, f32 arg1, f32 arg2, f32 arg3, f32 arg4, f32 arg5, s32 arg6, s32 arg7) {
    register s32 rs0 __asm__("$16");
    register u32 rs1 __asm__("$17");
    register u32 rs2 __asm__("$18");
    register s32 rs3 __asm__("$19");
    register u32 rs4 __asm__("$20");
    register f32 f25 __asm__("$f25") = arg0;
    register f32 f24 __asm__("$f24") = arg1;
    register f32 f23 __asm__("$f23") = arg2;
    register f32 f22 __asm__("$f22") = arg3;
    register f32 f21 __asm__("$f21") = arg4;
    register f32 f20 __asm__("$f20") = arg5;
    __asm__ volatile("" : "=r"(rs1), "=r"(rs2), "=r"(rs4));   /* s1/s2/s4: caller values until set */
    rs0 = arg7;
    rs3 = arg6;

    u32 *res;
    u32 *obj;
    u8 *car;
    /* The original's locals are fixed slots of its 288-byte frame (pos sp+128, tmp_mat sp+144, saved_mat sp+208,
       rot sp+272) and callees keep pointers to / read them. This C frame holds only register saves (< 128 bytes)
       and frame_parity grows it to 288 at the top: they are built in place. */
    f32 *pos, *rot, *saved_mat, *tmp_mat;
    s32 i;
    pos = (__typeof__(pos))__builtin_stack_address(); __asm__ volatile("" : "+r"(pos)); pos = (__typeof__(pos))((u8 *)pos + 128); __asm__ volatile("" : "+r"(pos));   /* opaque $sp + 128 */
    tmp_mat = (__typeof__(tmp_mat))__builtin_stack_address(); __asm__ volatile("" : "+r"(tmp_mat)); tmp_mat = (__typeof__(tmp_mat))((u8 *)tmp_mat + 144); __asm__ volatile("" : "+r"(tmp_mat));   /* opaque $sp + 144 */
    saved_mat = (__typeof__(saved_mat))__builtin_stack_address(); __asm__ volatile("" : "+r"(saved_mat)); saved_mat = (__typeof__(saved_mat))((u8 *)saved_mat + 208); __asm__ volatile("" : "+r"(saved_mat));   /* opaque $sp + 208 */
    rot = (__typeof__(rot))__builtin_stack_address(); __asm__ volatile("" : "+r"(rot)); rot = (__typeof__(rot))((u8 *)rot + 272); __asm__ volatile("" : "+r"(rot));   /* opaque $sp + 272 */

    res = (u32 *)PC(res_find)(0x6F336420, rs0);
    PC(render_obj_init)(*(void **)(GP32(0x120C) + 0x45C), (void *)*res, 0); PIN();
    *(void **)(*(s32 *)(GP32(0x120C) + 0x45C) + 0x74) = (void *)&GP32(0x35A0);

    for (i = 0; i < 16; i++) {
        ((u32 *)&GP32(0x35A0))[i] = 0;
    }

    GP32(0x35A0) = *(u32 *)(GP32(0x954) + 0x2000);
    GP32(0x35A4) = *(u32 *)(GP32(0x954) + 0x2000);
    GP32(0x35A8) = *(u32 *)(GP32(0x954) + 0xE000);
    GP32(0x35AC) = 0x3F800000;
    GP8(0x3630) = 1;
    GP8(0x3631) = 1;
    GP32(0x35E0) = 0x3F800000;
    GP32(0x35E4) = 0x3F800000;
    GP32(0x35E8) = 0x3F800000;
    GP32(0x35EC) = 0;
    for (i = 0; i < 8; i++) {
        ((u32 *)&GP32(0x35F0))[i] = 0;
    }
    GP32(0x3610) = 0x3ECCCCCD;
    GP32(0x3614) = 0x3ECCCCCD;
    GP32(0x3618) = 0x3ECCCCCD;
    GP32(0x361C) = 0x3F800000;

    obj = *(u32 **)(GP32(0x120C) + 0x45C);
    obj[0] = 0x3F800000; obj[1] = 0; obj[2] = 0; obj[3] = 0;
    obj[4] = 0; obj[5] = 0x3F800000; obj[6] = 0; obj[7] = 0;
    obj[8] = 0; obj[9] = 0; obj[10] = 0x3F800000; obj[11] = 0;
    obj[12] = 0; obj[13] = 0; obj[14] = 0; obj[15] = 0x3F800000;

    PC(camera_set_fov)(*(void **)(GP32(0x120C) + rs3 * 4 + 0xD8), 0, 1.0471976f); PIN();
    PC(scene_select_view)(rs3); PIN();
    PC(scene_set_camera_and_lod)(*(void **)(GP32(0x120C) + rs3 * 4 + 0xD8)); PIN();

    if (rs0 == 4) {
        PC(frontend_cam_update)(rs3, *(u8 *)(GP32(0x120C) + 0x461), 0); PIN();
        car = *(u8 **)(GP32(0x120C) + rs3 * 4 + 0xD8);
        *(f32 *)(car + 0x2F0) += *(f32 *)(car + 0x2D0) * f24;
        *(f32 *)(car + 0x2F4) += *(f32 *)(car + 0x2D4) * f24;
        *(f32 *)(car + 0x2F8) += *(f32 *)(car + 0x2D8) * f24;
        *(u32 *)(*(s32 *)(GP32(0x120C) + 0x45C) + 0x3C) = 0x3F666666;
        PC(camera_rebuild)(*(void **)(GP32(0x120C) + rs3 * 4 + 0xD8)); PIN();

        GP8(0x3630) = 2;
        GPF32(0x35B0) = -*(f32 *)(GP32(0x954) + 0x2000);
        GPF32(0x35B4) = -*(f32 *)(GP32(0x954) + 0x2000);
        GPF32(0x35B8) = -*(f32 *)(GP32(0x954) + 0xE000);
        GP32(0x35BC) = 0x3F800000;
        GP32(0x35F0) = 0x3F800000;
        GP32(0x35F4) = 0x3F800000;
        GP32(0x35F8) = 0x3F800000;
        GP32(0x35FC) = 0;
        GP32(0x3610) = 0x3F000000;
        GP32(0x3614) = 0x3F000000;
        GP32(0x3618) = 0x3F000000;
        PC(render_obj_draw_with_fx)(*(void **)(GP32(0x120C) + 0x45C), *(void **)(GP32(0x120C) + rs3 * 4 + 0xD8)); PIN();

        PC(frontend_cam_update)(rs3, *(u8 *)(GP32(0x120C) + 0x461), 2); PIN();
        car = *(u8 **)(GP32(0x120C) + rs3 * 4 + 0xD8);
        {
            f32 d = 0.02f - f24;
            *(f32 *)(car + 0x2F0) += *(f32 *)(car + 0x2D0) * d;
            *(f32 *)(car + 0x2F4) += *(f32 *)(car + 0x2D4) * d;
            *(f32 *)(car + 0x2F8) += *(f32 *)(car + 0x2D8) * d;
        }
        *(u32 *)(*(s32 *)(GP32(0x120C) + 0x45C) + 0x3C) = 0x3F666666;
        PC(camera_rebuild)(*(void **)(GP32(0x120C) + rs3 * 4 + 0xD8)); PIN();

        GP32(0x35E0) = 0x3F000000;
        GP32(0x35E4) = 0x3F000000;
        GP32(0x35E8) = 0x3F000000;
        GP32(0x35F0) = 0x3F000000;
        GP32(0x35F4) = 0x3F000000;
        GP32(0x35F8) = 0x3F000000;
        GP32(0x3610) = 0;
        GP32(0x3614) = 0;
        GP32(0x3618) = 0;
        PC(render_obj_draw_with_fx)(*(void **)(GP32(0x120C) + 0x45C), *(void **)(GP32(0x120C) + rs3 * 4 + 0xD8)); PIN();

        GP32(0x35E0) = 0x3F800000;
        GP32(0x35E4) = 0x3F800000;
        GP32(0x35E8) = 0x3F800000;
        GP32(0x3610) = 0x3E4CCCCD;
        GP32(0x3614) = 0x3E4CCCCD;
        GP32(0x3618) = 0x3E4CCCCD;
        PC(frontend_cam_update)(rs3, *(u8 *)(GP32(0x120C) + 0x461), 0); PIN();
        *(u32 *)(*(s32 *)(GP32(0x120C) + 0x45C) + 0x3C) = 0x3F800000;
    } else {
        PC(math_euler_to_matrix)(0.0f, 0.0f, 0.0f, *(void **)(GP32(0x120C) + 0x45C)); PIN();
        obj = *(u32 **)(GP32(0x120C) + 0x45C);
        pos[0] = ((f32 *)obj)[12] - ((f32 *)obj)[8];
        pos[1] = ((f32 *)obj)[13] - ((f32 *)obj)[9];
        pos[2] = ((f32 *)obj)[14] - ((f32 *)obj)[10];
        pos[3] = ((f32 *)obj)[15] - ((f32 *)obj)[11];

        if (rs0 == 1 || rs0 == 2 || rs0 == 3) {
            rot[0] = 0.0f;
            rot[1] = -0.03f;
            rot[2] = 0.0f;
            rot[3] = 1.0f;
            pos[1] += 0.5f;
            PC(frontend_cam_set_pos)(*(void **)(GP32(0x120C) + rs3 * 4 + 0xD8), pos, 0); PIN();
            PC(camera_build_lookat_basis)(pos, rot, (void *)(*(s32 *)(GP32(0x120C) + rs3 * 4 + 0xD8) + 0x2C0)); PIN();
            car = *(u8 **)(GP32(0x120C) + rs3 * 4 + 0xD8);
            *(f32 *)(car + 0x2F0) = pos[0];
            *(f32 *)(car + 0x2F4) = pos[1];
            *(f32 *)(car + 0x2F8) = pos[2];
            *(f32 *)(car + 0x2FC) = pos[3];
            PC(camera_rebuild)(car); PIN();
        } else {
            PC(frontend_cam_set_pos)(*(void **)(GP32(0x120C) + rs3 * 4 + 0xD8), pos, 0); PIN();
            PC(camera_set_rotation)(0.0f, 0.0f, 0.0f, *(void **)(GP32(0x120C) + rs3 * 4 + 0xD8), 1); PIN();
        }

        PC(math_euler_to_matrix)(f22, f21, f20, *(void **)(GP32(0x120C) + 0x45C)); PIN();
        obj = *(u32 **)(GP32(0x120C) + 0x45C);
        obj[12] = 0;
        obj[13] = 0;
        obj[14] = 0;
        f22 = 1.0f;                       /* s0 = 0x3F800000 / $f22 = 1.0 */
        f21 = f22 / f23;
        ((f32 *)obj)[15] = 3.0f * f21;

        tmp_mat[0] = 1.0f; tmp_mat[1] = 0.0f; tmp_mat[2] = 0.0f; tmp_mat[3] = 0.0f;
        tmp_mat[4] = 0.0f; tmp_mat[5] = 1.0f; tmp_mat[6] = 0.0f; tmp_mat[7] = 0.0f;
        tmp_mat[8] = 0.0f; tmp_mat[9] = 0.0f; tmp_mat[10] = 1.0f; tmp_mat[11] = 0.0f;
        rs1 = (u32)tmp_mat;
        f20 = GPF32(-0x5D40);
        f21 = -256.0f + f25;
        f22 = f22 / f20;
        tmp_mat[12] = f21;
        rs2 = (u32)saved_mat;
        rs4 = 0xC2E00000u;                /* -112.0f */
        { union { u32 u; f32 f; } m112 = { 0xC2E00000u }; f21 = m112.f; }
        f20 = f21 * f22 + 0.5f * f24;
        tmp_mat[13] = f20;
        tmp_mat[14] = 0.0f;
        tmp_mat[15] = 1.0f;

        car = *(u8 **)(GP32(0x120C) + rs3 * 4 + 0xD8);
        for (i = 0; i < 16; i++) {
            saved_mat[i] = ((f32 *)(car + 0x140))[i];
        }
        {
            f32 *dst = (f32 *)(car + 0x140);
            s32 r, c;
            for (r = 0; r < 4; r++) {
                for (c = 0; c < 4; c++) {
                    dst[r * 4 + c] = saved_mat[r * 4 + 0] * tmp_mat[0 * 4 + c] +
                                     saved_mat[r * 4 + 1] * tmp_mat[1 * 4 + c] +
                                     saved_mat[r * 4 + 2] * tmp_mat[2 * 4 + c] +
                                     saved_mat[r * 4 + 3] * tmp_mat[3 * 4 + c];
                }
            }
        }

        rs0 = GP32(0x120C);
        PC(render_obj_draw_with_fx)(*(void **)(GP32(0x120C) + 0x45C), car); PIN();

        car = *(u8 **)(GP32(0x120C) + rs3 * 4 + 0xD8);
        for (i = 0; i < 16; i++) {
            ((f32 *)(car + 0x140))[i] = saved_mat[i];
        }
    }
    PIN();
}
