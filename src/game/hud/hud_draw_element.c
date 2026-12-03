/* @orig func_001D6F30 0x001D6F30 */
#include "ps2types.h"
#include "engine/graphics/text.h"

/* Extern declarations for unknown and known callees */
extern u8 fptoui(f32 val); /* func_001200A8 */
extern void text_set_font(u32 value); /* func_0012B370 */
extern void text_draw(f32 x, f32 y, void *ptr); /* func_0012B3A0 */
extern void text_set_scale_xy(f32 scale_x, f32 scale_y); /* func_0012B880 */
extern void text_set_flags(u32 value); /* func_0012B8F0 */
extern void gs_ot_add_copy(u32, s32); /* func_0012C340 */
extern void render_flush_dirty_state(void); /* func_0012DF70 */
extern u32 tex_bank_get(s32 index); /* func_00164530 */
extern void prim_draw(s32 type, void *verts, u32 unk, void *uvs, s32 count); /* func_0016FD80 */

/* Extern declarations for global variables/structures */
extern TextManager *g_text_manager; /* gp - 0x7c40 */
extern u8 *g_render_state; /* gp - 0x7b50 */
extern u8 *g_prim_ctx; /* gp - 0x6640 */

/*
 * func_001D6F30
 * Renders or sets up 2D sprite/texture parameters depending on the type flag (*param_4).
 * Handles color conversion, coordinate calculation, and submission to the rendering pipeline.
 */
void hud_draw_element(f32 posX, f32 posY, f32 scale, u8 *data, f32 *colors) {
    u8 mode = *data;

    if (mode == 1) {
        f32 halfW = *(f32 *)(data + 8) * scale;
        f32 halfH = *(f32 *)(data + 12) * scale;
        u8 *sub = *(u8 **)(data + 4);
        u8 *info = (u8 *)tex_bank_get(0);
        u8 *anim = *(u8 **)(info + 0x10) + ((s8)sub[0x44] * 12);
        
        s64 t1 = ((s64)*(s16 *)(anim + 10) << 51) |
                 (0x2000000000000000LL) |
                 ((s64)*(s16 *)(anim + 6) << 37) |
                 (0x400000000LL) |
                 ((s64)(s8)sub[0x43] << 30) |
                 ((s64)(s8)sub[0x42] << 26) |
                 ((s64)(s8)sub[0x30] << 20) |
                 ((s64)*(s16 *)(sub + 10) << 14) |
                 (s64)*(s16 *)(sub + 8);
        *(s64 *)(g_render_state + 0x3d0) = t1;

        s64 t2 = ((s64)((sub[0x47] & 2) != 0) << 2) |
                 (s64)((sub[0x47] & 1) != 0);
        *(s64 *)(g_render_state + 0x3b0) = t2;

        s64 v0 = ((s64)*(s16 *)(sub + 0x2e) << 54) |
                 ((s64)*(s16 *)(sub + 0x2c) << 40) |
                 ((s64)*(s16 *)(sub + 0x22) << 34) |
                 ((s64)*(s16 *)(sub + 0x20) << 20) |
                 ((s64)*(s16 *)(sub + 0x16) << 14) |
                 (s64)*(s16 *)(sub + 0x14);
        *(s64 *)(g_render_state + 0x3c0) = v0;

        *(u32 *)(g_render_state + 0x3f8) = 1;
        *(u64 *)(g_render_state + 0x3f0) |= 0x10000ULL;
        *(s64 *)(g_render_state + 0x590) = 600;
        *(u8 *)(g_render_state + 0x5a0) &= ~1;
        *(u64 *)(g_render_state + 0x600) |= 0x20000ULL;

        render_flush_dirty_state();

        if (*(s32 *)(g_render_state + 0x608) != 0) {
            gs_ot_add_copy(*(u32 *)(g_render_state + 0x574), *(s32 *)((u8 *)(g_render_state) + 0x608));
            *(s32 *)(g_render_state + 0x610) += *(s32 *)(g_render_state + 0x608);
            *(s32 *)(g_render_state + 0x574) = *(s32 *)(g_render_state + 0x570) +
                                           *(s32 *)(g_render_state + 0x614) * 160000 +
                                           *(s32 *)(g_render_state + 0x610) * 16;
            *(s32 *)(g_render_state + 0x608) = 0;
        }

        f32 verts[8];
        verts[0] = posX - halfW;
        verts[1] = posY - halfH;
        *(u32 *)&verts[2] = 0x3f800000;
        *(u32 *)&verts[3] = 0x3f800000;
        verts[4] = posX + halfW;
        verts[5] = posY + halfH;
        *(u32 *)&verts[6] = 0x3f800000;
        *(u32 *)&verts[7] = 0x3f800000;

        u32 uvs[8];
        uvs[0] = 0;
        uvs[1] = 0;
        uvs[2] = 0;
        uvs[3] = 0x3f800000;
        uvs[4] = 0x3f800000;
        uvs[5] = 0x3f800000;
        uvs[6] = 0;
        uvs[7] = 0x3f800000;

        if (colors == NULL) {
            *(u32 *)(g_prim_ctx + 0xc0) = 0x3f000000;
            *(u32 *)(g_prim_ctx + 0xc4) = 0x3f000000;
            *(u32 *)(g_prim_ctx + 0xc8) = 0x3f000000;
            *(u32 *)(g_prim_ctx + 0xcc) = 0x3f800000;
        } else {
            *(u64 *)(g_prim_ctx + 0xc0) = *(u64 *)colors;
            *(f32 *)(g_prim_ctx + 0xc8) = colors[2];
            *(f32 *)(g_prim_ctx + 0xcc) = colors[3];
        }

        prim_draw(6, verts, 0, uvs, 2);
    } else if (mode == 0) {
        text_set_flags(0x202);
        g_text_manager->state.color_index = TEXT_COLOR_DEFAULT;
        TEXT_COLOR_BYTE(g_text_manager, 0) = fptoui(colors[0] * 255.0f);
        TEXT_COLOR_BYTE(g_text_manager, 1) = fptoui(colors[1] * 255.0f);
        TEXT_COLOR_BYTE(g_text_manager, 2) = fptoui(colors[2] * 255.0f);
        TEXT_COLOR_BYTE(g_text_manager, 3) = fptoui(colors[3] * 255.0f);
        text_set_font(*(u32 *)(data + 0x44));
        text_set_scale_xy(scale, scale);
        text_draw( posX, posY, data + 4);
    }
}
