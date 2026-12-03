/* @orig func_0017F790 0x0017F790 */
#include "ps2types.h"

/*
 * func_0017F790:
 * Updates active and queued state/timer slots for an entity or vehicle system.
 * Handles countdown timers, state transitions, audio/effects triggering,
 * and compacting the deferred event queue.
 */

// External function prototypes
extern s32 math_rand_next_a(void);
extern void util_mem_move(void *dst, const void *src, s32 n);
extern void stream_voice_enqueue(u16 id, u32 a1, s32 a2);
extern s32 ctos_pick_cue(s32 sound_id, s32 volume);
extern void car_powerup_clear_effects(void *obj, u32 mask);
extern void race_check_car_respawn(void *obj);
extern s32 car_powerup_roll_random(void *obj);
extern void car_powerup_activate(void *obj, s32 state, u32 flag, s32 param_4);
extern void hud_powerup_slot_activate(u8 id, s32 index);
extern void hud_powerup_slot_clear(u8 id, s32 index);
extern void hud_trigger_event_3570(u8 id, s32 index);
extern void hud_powerup_slot_set(u8 id, s32 index, s32 state);

// External global data references (gp-relative offsets)
extern struct {
    u8 pad[0x2c];
    s32 field_2C;
} *D_001F21C0; // 0xad0($gp)

extern s8 D_001F2145; // 0xa55($gp)
extern u32 D_001F22A0[]; // 0xbb0($gp)
extern struct {
    u8 pad[0x54];
    s32 count;
} D_001F2324[]; // 0xbe0($gp)
extern s32 D_001F2344[]; // 0xc34($gp)
extern s16 D_001EB7E8[]; // -0x5f10($gp) + 8 -> base array at -0x5f08
extern s32 D_001EB7E4[]; // -0x5f0c($gp)

void car_powerup_update(u8 *obj, s32 delta_time, u32 enable_mask) {
    s32 slot;
    s32 hud_slot;
    s32 i;
    s32 state_offset;
    u32 *p_sound_id;
    u8 *p_mode;
    u8 *p_sub;

    p_sound_id = D_001F22A0;
    slot = 0;
    hud_slot = 0;
    state_offset = 0;

    for (slot = 0; slot < 2; slot++, hud_slot++, state_offset += 4, p_sound_id++) {
        s8 current_state = (s8)obj[0x134 + slot];

        if (current_state >= 0) {
            if (((enable_mask & (1 << slot)) == 0) || (*(s32 *)(obj + 0x10c) != 0)) {
                goto check_timer;
            }

            p_sub = *(u8 **)(obj + 0x158);

            if (obj[0xc6] == 7) {
                s32 *p_timer = (s32 *)(p_sub + state_offset + 0x74);
                *p_timer -= delta_time;

                if ((*(s32 *)(obj + 0x124 + state_offset) - delta_time >= 0) || (current_state == 4)) {
                    if (*p_timer < 0) {
                        u8 *ext = *(u8 **)(obj + 0xec);
                        if (ext[0x6b0] == 0) {
                            if (current_state == 7 || current_state == 5 || 
                                current_state == 3 || current_state == 2 || 
                                current_state == 0) {
                                *p_timer += 0xe10;
                                goto check_timer;
                            }
                        }
                        goto state_transition;
                    }
                    goto check_timer;
                }
            } else {
                if (D_001F21C0->field_2C == 0) {
                    u32 idx = *p_sub;
                    /* 0x17F8C0: gp + 0xbe0 + idx * 0x5c + 0x54 == gp + 0xc34 + idx * 0x5c */
                    (*(s32 *)(ps2_gp + 0xc34 + idx * 0x5c))++;
                }

                if (D_001F2145 < 0 && current_state != 4) {
                    s32 rng = math_rand_next_a();
                    s32 sound_idx;
                    s32 handle;

                    if ((rng & 0xf) < 5) {
                        sound_idx = 8;
                    } else {
                        // Table lookup using short array
                        sound_idx = *(s16 *)((u8 *)D_001EB7E8 + current_state * 12) + 9;
                    }

                    handle = ctos_pick_cue(sound_idx & 0xff, 5);
                    if (handle >= 0) {
                        stream_voice_enqueue((u16)handle, (u32)obj, 1);
                    }
                }
            }

state_transition:
            obj[0x134 + slot] = (u8)-1;

            if (current_state == 4) {
                s32 next_state = car_powerup_roll_random(obj);

                if (next_state == 11 || next_state == 10 || next_state == 9 ||
                    next_state == 8 || next_state == 6 || next_state == 5 || 
                    next_state == 1) {

                    if (obj[0xc6] == 1 && D_001F21C0->field_2C == 0) {
                        u32 idx = **(u8 **)(obj + 0x158);
                        /* 0x17F9EC: gp + 0xc34 + idx * 0x5c */
                        (*(s32 *)(ps2_gp + 0xc34 + idx * 0x5c))--;
                    }

                    obj[0x134 + slot] = (u8)next_state;
                    *(s32 *)(obj + 0x124 + slot * 4) = *(s32 *)((u8 *)D_001EB7E4 + next_state * 12);
                    *(s32 *)(obj + 0x12c + slot * 4) = 0;

                    if (obj[0xc6] == 1) {
                        hud_powerup_slot_set(**(u8 **)(obj + 0x158), hud_slot, next_state & 0xff);
                    }
                    return;
                }

                if (obj[0xc6] == 1) {
                    s32 code = (next_state == 7) ? 0x10 : 0xd;
                    hud_powerup_slot_set(**(u8 **)(obj + 0x158), hud_slot, code);
                }

                car_powerup_activate(obj, next_state, 1, *(s32 *)(obj + 0x12c + state_offset));
            } else {
                car_powerup_activate(obj, current_state, 0, *(s32 *)(obj + 0x12c + state_offset));
            }

            if (obj[0xc6] == 1) {
                hud_trigger_event_3570(**(u8 **)(obj + 0x158), hud_slot);
                hud_slot--;
            }
            *(s32 *)(obj + 0x12c + state_offset) = 0;
            goto next_slot;

check_timer:
            {
                s32 *p_timer2 = (s32 *)(obj + 0x124 + state_offset);
                s32 timer_val = *p_timer2;

                if (timer_val >= 0 && *(s32 *)(obj + 0x12c + state_offset) <= 0) {
                    if (obj[0xc6] == 1 && *(s32 *)(obj + 0x10c) == 0) {
                        if (timer_val >= 0x2ee1 && (timer_val - delta_time) < 0x2ee1) {
                            s32 s_handle = ctos_pick_cue(0x43, 0x1e);
                            if (s_handle >= 0) {
                                stream_voice_enqueue((u16)s_handle, *p_sound_id, 0);
                            }
                        }
                    }

                    *p_timer2 = timer_val - delta_time;
                    if (*p_timer2 < 0) {
                        obj[0x134 + slot] = (u8)-1;
                        if (obj[0xc6] == 1) {
                            hud_powerup_slot_clear(**(u8 **)(obj + 0x158), hud_slot);
                            hud_slot--;
                        }
                    }
                }
            }
        }

next_slot:
        ;
    }

    // Secondary processing / queue compaction
    if ((s8)obj[0x134] < 0 && (s8)obj[0x135] >= 0 && *(s32 *)(obj + 0x130) <= 0) {
        obj[0x134] = obj[0x135];
        *(s32 *)(obj + 0x124) = *(s32 *)(obj + 0x128);
        *(s32 *)(obj + 0x12c) = *(s32 *)(obj + 0x130);
        obj[0x135] = (u8)-1;
        *(s32 *)(obj + 0x128) = -1;
        *(s32 *)(obj + 0x130) = 0;

        if (obj[0xc6] == 7) {
            u8 *sub = *(u8 **)(obj + 0x158);
            *(s32 *)(sub + 0x74) = *(s32 *)(sub + 0x78);
            *(s32 *)(sub + 0x78) = 0;
        }
    }

    for (i = 0; i < (s32)obj[0x136]; i++) {
        u8 *elem = obj + i * 8;
        s32 *elem_timer = (s32 *)(elem + 0x13c);

        if (*elem_timer >= 0) {
            *elem_timer -= delta_time;
            if (*elem_timer <= 0) {
                s8 elem_state = (s8)elem[0x138];

                if (i < 3) {
                    util_mem_move(elem + 0x138, obj + (i + 1) * 8 + 0x138, ((s32)obj[0x136] - i - 1) * 8);
                }

                obj[0x136]--;
                obj[obj[0x136] * 8 + 0x138] = (u8)-1;

                u32 mask = 0;
                u8 *scan = obj;
                for (s32 k = 0; k < (s32)obj[0x136]; k++, scan += 8) {
                    if ((s8)scan[0x138] >= 0) {
                        mask |= (1 << ((u32)(s8)scan[0x138] & 0x1f));
                    }
                }

                u32 state_bit = (1 << ((u32)elem_state & 0x1f));
                if ((state_bit & mask) == 0) {
                    if (obj[0xc6] != 1 && (elem_state == 11 || elem_state == 2)) {
                        u8 *sub = *(u8 **)(obj + 0x158);
                        sub[0x39] = 0;
                        race_check_car_respawn(obj);
                    }
                    *(u32 *)(obj + 0x120) &= ~state_bit;
                    car_powerup_clear_effects(obj, state_bit);
                }

                if (obj[0xc6] == 1) {
                    hud_powerup_slot_activate(**(u8 **)(obj + 0x158), i);
                }
                i--;
            }
        }
    }
}
