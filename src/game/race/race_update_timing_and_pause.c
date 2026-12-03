/* @orig func_00164D80 0x00164D80 */
#include "ps2types.h"

/* Forward declaration / Callees */
extern s64 timer_elapsed(s32 index); /* func_00163E60 */
extern void pad_stop_all_vibration(void); /* func_00123370 */
extern void race_poll_player_inputs(void); /* func_00173D30 */
extern void race_sync_car_timers(void); /* func_0017BA80 */
extern void audio_reset_all(void); /* func_001ABFA0 */
extern s32 replay_playback_inputs(void); /* func_001C7C80 */
extern void replay_record_inputs(s32); /* func_001C80A0 */

/* Structures inferred from member accesses */
struct SubEntity {
    u8 pad0[0xc];
    s32 field_c;
    s32 field_10;
    s32 field_14;
};

struct Entity {
    u8 pad0[0x10c];
    s32 field_10c;
    u8 pad1[0x48];
    struct SubEntity *sub; /* offset 0x158 */
};

struct MasterConfig {
    u8 pad0[0x28];
    s32 mode;       /* offset 0x28 */
    s32 is_active;  /* offset 0x2c */
};

/* Globals in small data / GP area (offset-addressed) */
extern u64 D_001F2090;             /* gp: 0x9a0 */
extern u64 D_001F2098;             /* gp: 0x9a8 */
extern u64 D_001F20A0;             /* gp: 0x9b0 */
extern u64 D_001F20A8;             /* gp: 0x9b8 */
extern s32 D_001F20CC;             /* gp: 0x9dc */
extern s32 D_001F20D0;             /* gp: 0x9e0 */
extern u8 D_001F20D4;              /* gp: 0x9e4 */
extern u8 D_001F20D5;              /* gp: 0x9e5 */
extern u8 D_001F2130;              /* gp: 0xa40 */
extern u8 D_001F2131;              /* gp: 0xa41 */
extern s8 D_001F2145;              /* gp: 0xa55 */
extern u8 D_001F21B1;              /* gp: 0xac1 */
extern u8 D_001F21BE;              /* gp: 0xace */
extern struct MasterConfig *D_001F21C0; /* gp: 0xad0 */
extern s32 D_001F21D0;             /* gp: 0xae0 */
extern u8 D_001F21E4;              /* gp: 0xaf4 */
extern s32 D_001F2270;             /* gp: 0xb80 */
extern struct Entity *D_001F227C[];/* gp: 0xb8c */
extern struct Entity *D_001F22A0;  /* gp: 0xbb0 */
extern struct Entity *D_001F22A4;  /* gp: 0xbb4 */
extern s32 D_001F22B4;             /* gp: 0xbc4 */
extern s32 D_001F22B8;             /* gp: 0xbc8 */
extern s32 D_001F22BC;             /* gp: 0xbcc */
extern s32 D_001F22C0;             /* gp: 0xbd0 */

/*
 * func_00164D80:
 * Main per-frame timing, state update, and entity synchronization loop.
 * Updates timer deltas, manages frame stepping, and copies state buffers.
 */
void race_update_timing_and_pause(void) {
    s32 i;
    s32 target_step;

    /* Calculate clamped step delta for primary timer */
    D_001F22B4 = (s32)((f32)(u32)(s32)(D_001F2098 - D_001F20A8) * 4.0690106e-06f + 0.5f);
    if (D_001F22B4 < 10) {
        D_001F22B4 = 10;
    } else if (D_001F22B4 > 40) {
        D_001F22B4 = 40;
    }

    /* Accumulate secondary delta */
    D_001F22BC = (s32)((f32)(u32)(s32)(D_001F2098 - D_001F20A0) * 4.0690106e-06f + 0.5f);
    D_001F22C0 += D_001F22BC;

    if (D_001F21BE == 0) {
        race_poll_player_inputs();
        if (D_001F2145 < 0) {
            if (D_001F21E4 == 4) {
                for (i = 0; i < D_001F21D0; i++) {
                    struct Entity *ent = (&D_001F22A0)[i];
                    if (ent != NULL) {
                        ent->sub->field_10 = ent->sub->field_14;
                    }
                }
            }

            if (D_001F21C0->is_active == 0) {
                if (D_001F21D0 > 0) {
                    D_001F20D0 = 0;
                    if (D_001F2145 < 0) {
                        if (D_001F21C0->mode == 1) {
                            if (D_001F22A0->field_10c == 0 ||
                                (D_001F21D0 > 1 && D_001F22A4->field_10c == 0)) {
                                replay_record_inputs(D_001F22B4);
                            }
                        } else if (D_001F227C[D_001F2270]->field_10c == 0) {
                            replay_record_inputs(D_001F22B4);
                        }
                    }
                }
            } else {
                if (D_001F22B8 > 3600) {
                    D_001F20D5 = 0;
                    D_001F20D4 = 0;
                    D_001F20D0 = 0;
                    D_001F20CC = 1;
                }

                if (D_001F20D0 == 0) {
                    if (D_001F21E4 == 4 && D_001F21B1 == 1) {
                        if ((D_001F21D0 < 1 || (D_001F22A0->sub->field_c != 0 && D_001F22A0->sub->field_10 == 0)) ||
                            (D_001F22A4 != NULL && (D_001F22A4->sub->field_c != 0 && D_001F22A4->sub->field_10 == 0))) {
                            D_001F21B1 = 2;
                            D_001F21E4 = 13;
                            D_001F2131 = 0;
                            D_001F2130 = 0;
                            audio_reset_all();
                            pad_stop_all_vibration();
                            if (D_001F22A0 != NULL) {
                                D_001F22A0->sub->field_10 = D_001F22A0->sub->field_c;
                            }
                            if (D_001F22A4 != NULL) {
                                D_001F22A4->sub->field_10 = D_001F22A4->sub->field_c;
                            }
                            race_sync_car_timers();
                        }
                    }

                    target_step = replay_playback_inputs();
                    if (target_step >= 0) {
                        while (D_001F22B4 < target_step) {
                            D_001F2098 = timer_elapsed(0);
                            D_001F22B4 = (s32)((f32)(u32)(s32)(D_001F2098 - D_001F20A8) * 4.0690106e-06f + 0.5f);
                        }
                        D_001F22B4 = target_step;
                    } else if (target_step == -1) {
                        D_001F21E4 = 11;
                    } else if (D_001F21B1 == 0) {
                        if (D_001F21E4 == 13) {
                            D_001F21B1 = 2;
                        } else {
                            D_001F21B1 = 1;
                        }
                    }
                }
            }
        }
    }

    D_001F20A0 = D_001F2090;
    D_001F20A8 = D_001F2098;

    if (D_001F20D0 == 0) {
        if (D_001F2145 < 0 && D_001F21E4 == 4) {
            for (i = 0; i < D_001F21D0; i++) {
                struct Entity *ent = (&D_001F22A0)[i];
                if (ent != NULL) {
                    ent->sub->field_14 = ent->sub->field_c;
                }
            }
        }
        D_001F22B8 += D_001F22B4;
    }
}
