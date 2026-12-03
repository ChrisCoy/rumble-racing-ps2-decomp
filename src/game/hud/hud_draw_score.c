/* @orig func_001D1CF0 0x001D1CF0 */
#include "ps2types.h"

extern s32 hud_get_player_mode(void *player_hud);
extern void hud_format_score(void *dst, s32 score);
extern void hud_score_draw_text(void *player_hud, void *text);

extern void *D_001F1CA0[]; /* per-player car/rig table */
extern u32 D_001EDB40[];   /* visibility flag table */

/* Formats and draws the stunt/race score (+0xBA0) when player mode >= 3 and score display is active. */
void hud_draw_score(void *player_hud)
{
    u8 text[128];
    u8 mode;
    s32 show = 0;

    mode = (u8)hud_get_player_mode(player_hud);
    if (mode >= 3) {
        s32 player_idx = *(s32 *)((u8 *)player_hud + 0xC90);
        u8 *car = (u8 *)D_001F1CA0[player_idx * 5];
        if (*(s32 *)(car + 0x10C) != 0) {
            show = 1;
        } else {
            u8 state_idx = *(u8 *)((u8 *)player_hud + 0xC47);
            if ((D_001EDB40[state_idx] & 0x400) != 0) {
                show = 1;
            }
        }
    }

    if (show != 0) {
        s32 score = *(s32 *)((u8 *)player_hud + 0xBA0);
        hud_format_score(text, score);
        hud_score_draw_text(player_hud, text);
    }
}
