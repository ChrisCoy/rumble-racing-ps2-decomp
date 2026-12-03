/* @orig func_0013EC00 0x0013EC00 */
#include "ps2types.h"

/* Forward declarations */
void car_mesh_ext_init(u8 *param_1, u8 *param_2);
extern void car_mesh_init(void *p1, void *p2); /* func_0013E420 */
extern void render_obj_init(u8 *dst, u32 val, s32 flag); /* func_00168230 */
extern void car_mesh_update_anim(f32 f12, void *a0, void *a1); /* func_0013E7A0 */
extern void car_mesh_submit_parts(void); /* func_0013E730 */

typedef struct Matrix4x4 {
    f32 m[4][4];
} Matrix4x4;

typedef struct Vec4 {
    f32 x, y, z, w;
} Vec4;

/**
 * func_0013EC00 - Initialize/configure object matrices and callbacks.
 * 
 * Sets up two transformation matrix blocks (identity 4x4 matrix followed by translation vector copy)
 * at offsets +0x750 and +0x710 within param_2, calls helper functions, and sets function pointers.
 */
void car_mesh_ext_init(u8 *param_1, u8 *param_2)
{
    Matrix4x4 *mat1;
    Matrix4x4 *mat2;

    car_mesh_init(param_1, param_2);

    render_obj_init(param_2 + 0x5e0, *(u32 *)(param_1 + 0x88), 0);
    *(u32 *)(param_2 + 0x654) = *(u32 *)(param_1 + 0x7c);

    /* First identity matrix at offset 0x750 */
    mat1 = (Matrix4x4 *)(param_2 + 0x750);
    mat1->m[0][0] = 1.0f;
    mat1->m[0][1] = 0.0f;
    mat1->m[0][2] = 0.0f;
    mat1->m[0][3] = 0.0f;

    mat1->m[1][0] = 0.0f;
    mat1->m[1][1] = 1.0f;
    mat1->m[1][2] = 0.0f;
    mat1->m[1][3] = 0.0f;

    mat1->m[2][0] = 0.0f;
    mat1->m[2][1] = 0.0f;
    mat1->m[2][2] = 1.0f;
    mat1->m[2][3] = 0.0f;

    mat1->m[3][0] = 0.0f;
    mat1->m[3][1] = 0.0f;
    mat1->m[3][2] = 0.0f;
    mat1->m[3][3] = 1.0f;

    /* Copy vector from param_1 + 0xA0 to param_2 + 0x780 (row 3 of transform at 0x750 / translation) */
    *(Vec4 *)(param_2 + 0x780) = *(Vec4 *)(param_1 + 0xa0);

    *(u32 *)(param_2 + 0x700) = *(u32 *)(param_1 + 0x8c);
    *(u32 *)(param_2 + 0x704) = *(u32 *)(param_1 + 0x90);

    render_obj_init(param_2 + 0x670, *(u32 *)(param_1 + 0x8c), 0);
    *(u32 *)(param_2 + 0x6e4) = *(u32 *)(param_1 + 0x7c);

    /* Second identity matrix at offset 0x710 */
    mat2 = (Matrix4x4 *)(param_2 + 0x710);
    mat2->m[0][0] = 1.0f;
    mat2->m[0][1] = 0.0f;
    mat2->m[0][2] = 0.0f;
    mat2->m[0][3] = 0.0f;

    mat2->m[1][0] = 0.0f;
    mat2->m[1][1] = 1.0f;
    mat2->m[1][2] = 0.0f;
    mat2->m[1][3] = 0.0f;

    mat2->m[2][0] = 0.0f;
    mat2->m[2][1] = 0.0f;
    mat2->m[2][2] = 1.0f;
    mat2->m[2][3] = 0.0f;

    mat2->m[3][0] = 0.0f;
    mat2->m[3][1] = 0.0f;
    mat2->m[3][2] = 0.0f;
    mat2->m[3][3] = 1.0f;

    /* Copy vector from param_1 + 0xB0 to param_2 + 0x740 (row 3 of transform at 0x710 / translation) */
    *(Vec4 *)(param_2 + 0x740) = *(Vec4 *)(param_1 + 0xb0);

    /* Function callbacks and flags */
    *(void (**)(void))(param_2 + 0x04) = car_mesh_update_anim;
    *(void (**)(void))(param_2 + 0x08) = car_mesh_submit_parts;
    *(u32 *)(param_2 + 0x0c) = 0;
}
