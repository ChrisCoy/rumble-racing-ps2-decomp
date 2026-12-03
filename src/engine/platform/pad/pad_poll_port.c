/* @orig func_00122A00 0x00122A00 */
#include "ps2types.h"

/* Forward declaration of State */
struct State;

/* Known and unknown callees */
extern void pad_state_reset(struct State *state);
extern s32 scePadRead(u32 a0, u32 a1, void *a2);
extern s32 scePadGetState(u32 a0, u32 a1);
extern s32 scePadGetReqState(u32 a0, u32 a1);
extern s32 scePadInfoAct(u32 a0, u32 a1, s32 a2, s32 a3);
extern s32 scePadInfoMode(u32 a0, u32 a1, s32 a2, s32 a3);
extern s32 scePadSetMainMode(u32 a0, u32 a1, s32 a2, s32 a3);
extern void scePadSetActDirect(u32 a0, u32 a1, void *a2);
extern s32 scePadSetActAlign(u32 a0, u32 a1, void *a2);
extern s32 scePadInfoPressMode(u32 a0, u32 a1);

/* Globals */
extern u8 D_001EF38E; /* -0x2362($gp) */
extern u8 D_001EF38D; /* -0x2363($gp) */
extern s32 D_001EF388; /* -0x2368($gp) */
extern u32 D_001EF640; /* -0x20b0($gp) */

/*
 * State structure representing the object passed in $a3 / state
 */
struct State {
    u8 pad0;        /* 0x00 */
    u8 unk1;        /* 0x01 */
    u8 unk2;        /* 0x02 */
    u8 unk3;        /* 0x03 */
    u8 pad4[4];     /* 0x04 */
    s32 mode;       /* 0x08 */
    u8 pad_type_c;  /* 0x0C */
    u8 pad_type_d;  /* 0x0D */
    u8 pad0E[2];    /* 0x0E */
    s32 unk10;      /* 0x10 */
    s32 unk14;      /* 0x14 */
    u8 slot[2];     /* 0x18 */
    u8 map[2];      /* 0x1A */
    s32 timers[2];  /* 0x1C */
    u8 buf[6];      /* 0x24 */
    u8 flag2A;      /* 0x2A */
    u8 pad2B;       /* 0x2B */
    u8 pad2C[4];    /* 0x2C */
};
_Static_assert(__builtin_offsetof(struct State, pad_type_c) == 0x0C, "pad_type_c");
_Static_assert(__builtin_offsetof(struct State, unk10) == 0x10, "unk10");
_Static_assert(__builtin_offsetof(struct State, slot) == 0x18, "slot");
_Static_assert(__builtin_offsetof(struct State, timers) == 0x1C, "timers");
_Static_assert(__builtin_offsetof(struct State, buf) == 0x24, "buf");
_Static_assert(__builtin_offsetof(struct State, flag2A) == 0x2A, "flag2A");

/*
 * Controller / input state management and device polling handler.
 */
void pad_poll_port(u32 port, u32 subport, u8 *pad_data, struct State *state) {
    s32 status;
    s32 val;
    s32 i;

    state->unk2 = 0;
    status = scePadGetState(port, subport);
    if (status == 0) {
        state->pad_type_c = 0;
        state->pad_type_d = 0;
        pad_state_reset(state);
        return;
    }

    val = state->mode;
    if (val == 0x47) {
        s32 res = scePadGetReqState(port, subport);
        if (res == 1) {
            state->mode--;
        } else if (res == 0) {
            if (scePadInfoPressMode(port, subport) == 1) {
                state->pad_type_c = 4;
                state->pad_type_d = 4;
            } else {
                state->pad_type_c = 3;
                state->pad_type_d = 3;
            }
            state->mode = 99;
        }
    } else if (val == 0x46) {
        if (scePadSetActAlign(port, subport, &state->buf[0]) != 0) {
            state->mode++;
        }
    } else if (val == 0x29) {
        s32 res = scePadGetReqState(port, subport);
        if (res == 1) {
            state->mode--;
        } else if (res == 0) {
            state->pad_type_c = 2;
            if (scePadInfoPressMode(port, subport) == 0) {
                state->pad_type_d = 3;
            } else {
                state->pad_type_d = 4;
            }
            state->mode = 99;
        }
    } else if (val == 0x28) {
        if (scePadSetActAlign(port, subport, &state->buf[0]) != 0) {
            state->mode++;
        }
    } else if (val == 0) {
        if (status == 6 || status == 2) {
            state->unk10 = scePadInfoMode(port, subport, 1, 0);
            if (state->unk10 != 0) {
                state->unk14 = scePadInfoMode(port, subport, 2, 0);
                if (state->unk14 > 0) {
                    state->unk10 = state->unk14;
                }

                if (state->unk14 == 7) {
                    state->mode = 0x46;
                } else if (state->unk14 == 4) {
                    state->mode = 0x28;
                    if (D_001EF38E != 0) {
                        s32 count = scePadInfoMode(port, subport, 4, -1);
                        s32 idx = 0;
                        if (count > 0) {
                            do {
                                if (scePadInfoMode(port, subport, 4, idx) == 7) {
                                    break;
                                }
                                idx++;
                            } while (idx < count);
                        }
                        if (idx < count) {
                            if (scePadSetMainMode(port, subport, idx, 3) == 1) {
                                state->mode = 0;
                            }
                        }
                    }
                } else if (state->unk14 == 0) {
                    if (state->unk10 == 4) {
                        state->pad_type_c = 2;
                        state->pad_type_d = 2;
                    } else {
                        state->pad_type_c = 1;
                        state->pad_type_d = 1;
                    }
                    state->mode = 99;
                } else {
                    state->pad_type_c = 1;
                    state->pad_type_d = 1;
                    state->mode = 99;
                }

                if (state->mode != 99) {
                    s32 k;
                    u8 counter = 0;
                    for (k = 0; k < 6; k += 2) {
                        state->buf[k] = 0xFF;
                        state->buf[k + 1] = 0xFF;
                    }
                    state->map[0] = 0xFF;
                    state->map[1] = 0xFF;

                    s32 num = scePadInfoAct(port, subport, -1, 0);
                    if (num > 2) {
                        num = 2;
                    }
                    if (num > 0) {
                        s32 j = 0;
                        do {
                            s32 type = scePadInfoAct(port, subport, j, 3);
                            if (type == 0) {
                                if (state->map[0] == 0xFF) {
                                    state->buf[j] = counter;
                                    state->map[0] = counter;
                                    counter++;
                                }
                            } else if (type == 1) {
                                if (state->map[1] == 0xFF) {
                                    state->buf[j] = counter;
                                    state->map[1] = counter;
                                    state->flag2A = 1;
                                    counter++;
                                }
                            }
                            j++;
                        } while (j < num);
                    }
                }

                if (state->mode == 0x28 || state->mode == 0x46) {
                    if (scePadSetActAlign(port, subport, &state->buf[0]) != 0) {
                        state->mode++;
                    }
                }
            }
        }
    }

    if (state->mode == 99 && (status == 6 || status == 2)) {
        if (scePadRead(port, subport, pad_data) != 0 && pad_data[0] == 0) {
            u16 buttons = (u16)((pad_data[2] << 8) | pad_data[3]);
            u16 *btn_ptr = (u16 *)&pad_data[2];
            *btn_ptr = buttons ^ 0xFFFF;
            state->unk2 = 1;

            if (D_001EF38D != 0) {
                u8 c = state->pad_type_c;
                if (c == 3 || c == 4) {
                    if (pad_data[6] >= 0xAB) {
                        *btn_ptr = (*btn_ptr | 0x2000) & 0x7FFF;
                    } else if (pad_data[6] < 0x56) {
                        *btn_ptr = (*btn_ptr | 0x8000) & 0xDFFF;
                    }

                    if (pad_data[7] >= 0xAB) {
                        *btn_ptr = (*btn_ptr | 0x4000) & 0xEFFF;
                    } else if (pad_data[7] < 0x56) {
                        *btn_ptr = (*btn_ptr | 0x1000) & 0xBFFF;
                    }
                }
            }
        }

        if (pad_data[1] != 0) {
            if (state->unk1 != 0 && pad_data[1] != state->unk1) {
                pad_state_reset(state);
            }
            state->unk1 = pad_data[1];
        }
    }

    for (i = 0; i < 2; i++) {
        if (state->timers[i] != 0 && state->timers[i] < D_001EF388) {
            u8 slot_idx = state->map[i];
            if (slot_idx != 0xFF) {
                state->slot[slot_idx] = 0;
            }
            state->timers[i] = 0;
            state->unk3 = 1;
        }
    }

    if (state->unk3 != 0 && (D_001EF640 & 1) == port) {
        scePadSetActDirect(port, 0, &state->slot[0]);
        state->unk3 = 0;
    }
}
