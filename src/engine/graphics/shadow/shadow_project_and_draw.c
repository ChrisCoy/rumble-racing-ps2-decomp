/* @orig func_001CEC10 0x001CEC10 */
#include "ps2types.h"

/*
 * Callee declarations (parameter order as in each callee's own definition)
 */
/* returns func_001B5F40's result (tail of the function); original masks andi $s1, $v0, 0xff */
extern u32 shadow_collect_terrain_quads(u8 *obj, void *param_2, void *eye_pos); /* func_001CE6E0 */
extern void shadow_transform_uvs(f32 m00, f32 m10, f32 m01, f32 m11); /* func_001CEB00 */
extern void shadow_build_vif_packet(u8 *obj); /* func_001CE640 */
extern void gs_ot_select_layer(s32 param); /* func_0012C1B0 */
extern void gs_ot_set_mode(u8 flag, f32 value); /* func_0012C270 */
extern void shadow_setup_gs_state(u32 a0, u32 a1); /* func_001CDED0 */
extern void gs_ot_add_ref(u32 src, u32 qwc); /* func_0012C290 */
extern void shadow_flush_render_state(void); /* func_001CE570 */

/*
 * func_001CDD20 is a naked VU0 routine:
 * it takes  a0 = matrix, a1 = vector, a2/a3/t0/t1 = four f32 outputs, $f12 = scale,
 * which is exactly the EABI register assignment for this prototype.
 */
extern void shadow_calc_proj_axes(void *mat, void *vec, f32 *out0, f32 *out1, f32 *out2, f32 *out3, f32 scale); /* func_001CDD20 */

/*
 * func_001CEC10
 *
 * Per-frame camera/view update: builds the visible quad list (func_001CE6E0),
 * if the flag at +0x25d8 is clear derives four view parameters with
 * func_001CDD20 and applies them (func_001CEB00), runs func_001CE640, and when
 * anything was visible sets up the renderer and kicks the display list.
 */
void shadow_project_and_draw(u8 *obj, u32 arg1, void *mat, void *eye_pos)
{
    u8 status;
    f32 out[4];

    status = (u8)(shadow_collect_terrain_quads(obj, (void *)arg1, eye_pos) & 0xFF);

    if (obj[0x25d8] == 0) {
        shadow_calc_proj_axes(mat, obj + 0x25c0, &out[0], &out[1], &out[2], &out[3], *(f32 *)(obj + 0x25d4));
        shadow_transform_uvs(out[0], out[1], out[2], out[3]);
    }

    shadow_build_vif_packet(obj);

    if (status != 0) {
        s32 index;

        gs_ot_select_layer(1);
        gs_ot_set_mode(2, 0.0f);
        shadow_setup_gs_state((u32)obj, arg1);

        /* index * 4800 (0x12C0) */
        index = *(s32 *)(obj + 0x2584);
        gs_ot_add_ref((u32)(obj + index * 0x12c0), *(u32 *)(obj + 0x2580));
        shadow_flush_render_state();
    }
}
