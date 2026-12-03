/* @orig func_001C67F0 0x001C67F0 */
#include "ps2types.h"

/* Unknown callees */
extern void scene_clear_draw_lists(void);
extern void scene_cull_views(void);
extern void track_update_env_phase(u32);
extern void fx_subsystems_update(f32);
extern void frontend_showroom_step_car_anim(s32, s32);
extern void frontend_cam_update(s32, s32, s32);
extern void car_destroy_noop(void);

/* Globals */
extern u32 D_001F22B4; /* 0xbc4($gp) */
extern s32 D_001ED9B4; /* -0x3d3c($gp) */
extern u8 *D_001F28FC; /* 0x120c($gp) */
extern u8 D_001F4BD0[]; /* 0x34e0($gp) */

/* Indirect call: EABI puts the float in $f12 and the pointer in $a0, exactly as the original. */
static inline void call_eabi_f_p(void *fn, f32 f, void *p)
{
    ((void (*)(f32, void *))fn)(f, p);
}

struct Item {
    u8 pad0[8];
    void (*callback)(f32);
};

struct Entry {
    u8 pad[0x738];
    u32 active;
    u32 id;
};

/*
 * func_001C67F0
 * Performs UI/sound/game state updates across up to param_1 elements,
 * calculating layout coordinates depending on single/multi-item modes,
 * invoking callbacks and cleaning up missing entries.
 */
void frontend_showroom_update(s32 count)
{
    s32 i;
    s32 j;
    s32 k;
    f32 *layout;
    u8 *base;
    f32 scale;
    union {
        u32 u;
        f32 f;
    } arg;

    scene_clear_draw_lists();
    scene_cull_views();
    track_update_env_phase(D_001F22B4);

    arg.u = 0x3C87FCB9;
    fx_subsystems_update(arg.f);

    if (count > 0) {
        layout = (f32 *)D_001F4BD0;
        for (i = 0; i < count; i++) {
            j = 1;
            if (i == 0 && D_001ED9B4 > 1) {
                j = D_001ED9B4;
            }

            while (j != 0) {
                struct Item *item;
                j--;
                item = *(struct Item **)(D_001F28FC + (i + j) * 4 + 0x780);
                if (item != NULL) {
                    frontend_showroom_step_car_anim(i + j, count);
                    call_eabi_f_p((void *)item->callback, arg.f, item);
                }
            }

            scale = (f32)*(s32 *)(D_001F28FC + i * 4 + 0x794);
            if (count == 1) {
                layout[1] = (scale / 600.0f) * 64.0f * 0.0009765625f + 1.6875f;
                layout[2] = (scale / 600.0f) * 64.0f * 0.0009765625f + 0.875f;
            } else {
                layout[1] = (scale / 1100.0f) * 64.0f * 0.0009765625f + 2.375f;
                layout[2] = (scale / 500.0f) * 64.0f * 0.0009765625f + 1.25f;
            }

            frontend_cam_update(i, count, 1);
            layout = (f32 *)((u8 *)layout + 0xC);
        }
    }

    base = D_001F28FC;
    for (i = 0; i < 3; i++) {
        struct Entry *entry = (struct Entry *)(base + i * 0x14);
        if (entry->active != 0) {
            for (k = 0; k < count; k++) {
                if (entry->id == *(u32 *)(D_001F28FC + k * 4 + 0x780)) {
                    break;
                }
            }
            if (k == count) {
                car_destroy_noop();
            }
        }
    }
}
