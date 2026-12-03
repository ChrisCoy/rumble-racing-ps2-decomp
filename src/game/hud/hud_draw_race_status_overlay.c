/* @orig func_001AF910 0x001AF910 */
#include "ps2types.h"

// Forward declarations of callees
extern void text_set_font(u32 value); /* func_0012B370 */
extern u8   fptoui(f32 val); /* func_001200A8 */
extern void sprintf(char *dst, const char *fmt, ...); /* func_0011AA40 */
extern void text_set_advance_scale(f32 scale); /* func_0012B870 */
extern void text_set_scale_xy(f32 sx, f32 sy); /* func_0012B880 */
extern f32  text_get_width(void *param); /* func_0012B890 */
extern void text_set_flags(u32 flags); /* func_0012B8F0 */
extern void text_draw(f32 x, f32 y, void *param); /* func_0012B3A0 */
extern void gfx_draw_quad_solid(f32 x, f32 y, f32 w, f32 h, void *dst); /* func_001AEC40 */

// External global variables / symbols
extern u8 D_001ED080[]; // -0x4670($gp)
extern u8 D_001ED090[]; // -0x4660($gp)
extern f32 D_001ECFA0;  // -0x4750($gp)
extern f32 D_001ECFA4;  // -0x474c($gp)
extern f32 D_001ECFA8;  // -0x4748($gp)
extern f32 D_001ECFAC;  // -0x4744($gp)
extern f32 D_001ED000;  // -0x46f0($gp)
extern f32 D_001ED004;  // -0x46ec($gp)
extern f32 D_001ED008;  // -0x46e8($gp)
extern f32 D_001ED00C;  // -0x46e4($gp)
extern void *D_001ECE34; // -0x48bc($gp)
extern const char *D_001ECE38; // -0x48b8($gp)
extern u8 *g_text_manager;  // -0x7c40($gp)
extern u8 D_001F21B2;   // 0xac2($gp)
extern s32 D_001F21D0;  // 0xae0($gp)
extern u32 D_001F22C0;  // 0xbd0($gp)
extern void *D_001F22A0[]; // 0xbb0($gp)

/*
 * func_001AF910:
 * Renders HUD / UI elements, player position/name overlays and background boxes
 * based on active player bitmasks and configuration.
 */
void hud_draw_race_status_overlay(void)
{
    f32 width;
    f32 posX;
    f32 posY;
    s32 i;
    char textBuf[32];

    if (D_001F21B2 == 0) {
        return;
    }

    text_set_advance_scale(1.0f);

    if (D_001F22C0 & 0x200) {
        g_text_manager[0xdc] = 0x12;
        g_text_manager[0x94] = fptoui(255.0f * D_001ECFA0);
        g_text_manager[0x95] = fptoui(255.0f * D_001ECFA4);
        g_text_manager[0x96] = fptoui(255.0f * D_001ECFA8);
        g_text_manager[0x97] = fptoui(255.0f * D_001ECFAC);
    } else {
        g_text_manager[0xdc] = 0x12;
        g_text_manager[0x94] = fptoui(255.0f * D_001ED000);
        g_text_manager[0x95] = fptoui(255.0f * D_001ED004);
        g_text_manager[0x96] = fptoui(255.0f * D_001ED008);
        g_text_manager[0x97] = fptoui(255.0f * D_001ED00C);
    }

    g_text_manager[0xf0] = 0;
    *(u32 *)&g_text_manager[0xf8] = 0x3ba3d70a; // 0.0050f
    *(u32 *)&g_text_manager[0xfc] = 0x3bc49ba6; // 0.0060f

    text_set_font(2);
    text_set_scale_xy(0.9f, 0.9f);
    text_set_flags(0x10002);

    for (i = 0; i < D_001F21D0; i++) {
        u8 *playerObj = *(u8 **)((u8 *)D_001F22A0[i] + 0x158);
        u8 playerIdx = *playerObj;

        if (D_001F21B2 & (1 << playerIdx)) {
            f32 w1;
            f32 w2;

            sprintf(textBuf, (const char *)0x1e9370, D_001ECE38, playerIdx + 1);

            w1 = text_get_width(D_001ECE34);
            w2 = text_get_width(textBuf);

            if (w1 <= w2) {
                width = w2;
            } else {
                width = w1;
            }

            width += 0x1.cac0820000000p-6f /* 0x3CE56041 (orig; decimal 0.028 rounds elsewhere) */;

            if (*playerObj == 0) { /* orig re-reads the byte (lbu v0,0(s1)) */
                posX = 0.04f;
            } else {
                posX = (1.0f - width) - 0.04f;
            }

            posY = 0.828f;

            gfx_draw_quad_solid( posX, posY, width, 0.132f, D_001ED080);
            gfx_draw_quad_solid( posX + 0.005f, 0.833f, width - 0.01f, 0.122f, D_001ED090);

            posY += 0.009f;
            posX += 0.5f * width;

            text_draw(posX, posY, D_001ECE34);
            text_draw(posX, posY + 0.05f, textBuf);
        }
    }

    text_set_scale_xy(1.0f, 1.0f);
}
