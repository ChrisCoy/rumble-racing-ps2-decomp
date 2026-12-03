/* @orig func_001815D0 0x001815D0 */
#include "ps2types.h"

/*
 * External function declarations
 */
extern void hud_trigger_boost_popup(u8 id, f32 val);
extern void audio_play_3d_sfx(s32 id, void *pos, f32 f12, f32 f13);
extern void audio_3d_channel_stop(s16 val);

/*
 * Globals accessed via $gp-relative offsets
 * 0x0018167C: lw $v0, 0xad0($gp) -> D_001F21C0
 * 0x00181690: addiu $v0, $gp, 0xc30 -> &D_001F2320
 */
extern struct {
    u8 pad[0x2c];
    s32 field_2C;
} *D_001F21C0;

extern s32 D_001F2320[];

/*
 * func_001815D0
 * Handles sound/state update for an entity event or collision.
 */
s32 actor_timebonus_on_collect(u8 *arg0, u8 *arg1) {
    if (arg1 != NULL) {
        u8 state = *(u8 *)(arg1 + 0xc6);
        if (state == 1 || state == 7) {
            if (state == 1) {
                if (*(s32 *)(arg1 + 0x10c) == 0) {
                    u8 *sub = *(u8 **)(arg1 + 0x158);
                    s8 val = *(s8 *)(arg0 + 0xf4);
                    s32 mult = val * 0x4b0;
                    *(s32 *)(sub + 8) += mult;
                    *(s32 *)(sub + 0x28) = 0x960;
                    *(s16 *)(sub + 0x2c) = (s16)val;
                    *(s16 *)(sub + 0x2e) = 0;
                    hud_trigger_boost_popup(sub[0], (f32)(s32)val);

                    if (D_001F21C0->field_2C == 0) {
                        u8 idx = sub[0];
                        D_001F2320[idx * 23]++;
                    }
                }
            }

            audio_play_3d_sfx(0x121, arg1 + 0x40, 1.0f, 1.0f);

            if (*(s16 *)(arg0 + 0xcc) != 0 && (*(u32 *)(arg0 + 0xd4) & 0x01000000) != 0) {
                audio_3d_channel_stop(*(s16 *)(arg0 + 0xce));
                *(u32 *)(arg0 + 0xd4) &= ~0x01000000;
                *(s16 *)(arg0 + 0xce) = -1;
            }

            if ((*(u16 *)(arg0 + 0xf0) & 1) != 0) {
                s8 val = *(s8 *)(arg0 + 0xf4);
                s32 abs_val = val < 0 ? -val : val;
                *(s32 *)(arg0 + 0xec) = (abs_val + 1) * 0x4b0;
                return 0;
            }

            *(s16 *)(arg0 + 0xc4) = -1;
            return 1;
        }
    }

    return 0;
}
