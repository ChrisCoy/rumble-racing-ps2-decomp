/* @orig func_001AE660 0x001AE660 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern s8 audio_3d_channel_start(u16 a0, void *a1, f32 f12, f32 f13); /* func_001AD8F0 */
extern void audio_3d_channel_update(void *pos, s32 channel, f32 x, f32 y); /* func_001AD9C0 */
extern void audio_3d_channel_stop(s32 index); /* func_001ADAF0 */

/*
 * External global symbols
 */
extern void *D_001F36E4;
extern void *g_scene_mgr; /* D_001EB0A8 */
extern u8 D_001F2388;

struct Entity {
    u8 pad_00[0xd0];
    f32 pos[3];
    u8 pad_dc[0x88];
    u16 unk_164;
    s16 state_166;
    u8 pad_168[0x10];
    struct Entity *next;
};

/*
 * func_001AE660:
 * Iterates through an entity list and updates their state based on
 * distance checks (threshold 1600.0f) against primary/secondary targets.
 */
void track_anim_props_update_audio(void) {
    struct Entity *ent;
    f32 *target1;
    f32 *target2;
    f32 min_dist_sq;
    f32 dx, dy, dz, dist_sq;
    u8 *context;

    ent = (struct Entity *)D_001F36E4;
    if (ent == NULL) {
        return;
    }

    context = (u8 *)g_scene_mgr;
    target1 = (f32 *)(*(u8 **)(context + 0x8) + 0x2f0);
    target2 = target1;

    if (*(s32 *)(context + 0x2340) == 2 && D_001F2388 == 0) {
        target2 = (f32 *)(*(u8 **)(context + 0x11a4) + 0x2f0);
    }

    min_dist_sq = 1600.0f;

    while (ent != NULL) {
        dx = target1[0] - ent->pos[0];
        dy = target1[1] - ent->pos[1];
        dz = target1[2] - ent->pos[2];
        dist_sq = dx * dx + dy * dy + dz * dz;

        if (dist_sq < min_dist_sq) {
            min_dist_sq = dist_sq;
        }

        if (target2 != target1) {
            dx = target2[0] - ent->pos[0];
            dy = target2[1] - ent->pos[1];
            dz = target2[2] - ent->pos[2];
            dist_sq = dx * dx + dy * dy + dz * dz;

            if (dist_sq < min_dist_sq) {
                min_dist_sq = dist_sq;
            }
        }

        if (min_dist_sq < 1600.0f) {
            if (ent->state_166 < 0) {
                s8 res = audio_3d_channel_start( ent->unk_164, &ent->pos, 1.0f, 1.0f);
                ent->state_166 = (s16)res;
            } else {
                audio_3d_channel_update(&ent->pos, ent->state_166, 1.0f, 1.0f);
            }
            min_dist_sq = 1600.0f;
            ent = ent->next;
        } else {
            if (ent->state_166 >= 0) {
                audio_3d_channel_stop(ent->state_166);
                ent->state_166 = -1;
            }
            ent = ent->next;
        }
    }
}
