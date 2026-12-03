#include "ps2types.h"

struct HudScoreState {
    u8 pad_000[0xB80];
    u8 dirty;      /* 0xB80 */
    u8 pad_B81[0x23];
    s32 score;     /* 0xBA4 */
};

/*
 * hud_score_add (@orig func_001D0B70)
 *
 * Marks the HUD score widget dirty (+0xB80 = 1) and adds `delta` to score (+0xBA4).
 */
void hud_score_add(struct HudScoreState *hud, s32 delta)
{
    hud->dirty = 1;
    hud->score += delta;
}
