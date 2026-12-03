/* @orig func_00175AC0 0x00175AC0 */
#include "ps2types.h"

/* Forward declarations */
extern f32 car_predict_air_time(void *param_1);
extern u32 math_rand_next_b(void);

/**
 * func_00175AC0 - Updates AI/driver action state and timers.
 * 
 * @param car   Pointer to car/vehicle struct
 * @param dt    Delta time or ticks to decrement
 */
void ai_update_stunt_timers(u8 *car, s32 dt) {
    u8 *sub = *(u8 **)(car + 0x158);
    u8 *state = *(u8 **)(car + 0xec);

    if ((*(u32 *)(state + 0x1c) & 0x02000000) != 0) {
        if (sub[0x3e] < 2) {
            if (sub[0x3e] < 2 || (sub[0x40] == 0 && sub[0x41] == 0)) {
                if (*(s32 *)(sub + 0x84) < 0x960) {
                    *(s32 *)(sub + 0x84) = 0x960;
                }
            }
        }
    }

    if (*(s32 *)(sub + 0x84) >= 0) {
        *(s32 *)(sub + 0x84) -= dt;
    }

    state[0xa14] = 0;
    state[0xa15] = 0;
    state[0xa16] = 0;

    if (*(u32 *)(sub + 0x80) != 0) {
        if (state[0x6b0] != 0) {
            *(s32 *)(sub + 0x8c) = -1;
            *(s32 *)(sub + 0x88) = -1;
            *(u32 *)(sub + 0x80) = 0;
            *(s32 *)(sub + 0x84) = 0x4b0;
            return;
        }

        if (*(u32 *)(sub + 0x80) & 3) {
            if (*(s32 *)(sub + 0x88) <= 0) {
                *(u32 *)(sub + 0x80) &= ~3;
            } else {
                if ((*(u32 *)(sub + 0x80) & 1) == 0) {
                    state[0xa14] = 1;
                } else {
                    state[0xa14] = (u8)-1;
                }
                *(s32 *)(sub + 0x88) -= dt;
            }
        }

        if (*(u32 *)(sub + 0x80) & 0xc) {
            if (*(s32 *)(sub + 0x8c) <= 0) {
                *(u32 *)(sub + 0x80) &= ~0xc;
            } else {
                if (*(u32 *)(sub + 0x80) & 4) {
                    state[0xa15] = 1;
                } else {
                    state[0xa15] = (u8)-1;
                }
                *(s32 *)(sub + 0x8c) -= dt;
            }
        }

        if ((s8)state[0xa15] != 0 || (s8)state[0xa14] != 0) {
            state[0xa17] = 1;
        } else {
            state[0xa17] = 0;
        }

        if (*(u32 *)(sub + 0x80) == 0) {
            *(s32 *)(sub + 0x84) = 0x78;
        }
    } else {
        if (*(s32 *)(sub + 0x84) <= 0) {
            s16 index = *(s16 *)(sub + 0x50);
            u8 *node = *(u8 **)(sub + 0x10) + ((s32)index << 5);
            if ((*(u16 *)(node + 0x18) & 0x200) == 0) {
                if (state[0x6b0] != 0) {
                    *(s32 *)(sub + 0x84) = 0x78;
                } else if (*(f32 *)(state + 0xa0c) > 0.25f) {
                    f32 f20 = car_predict_air_time(state);
                    if (f20 > 1.04f) {
                        u32 randVal = math_rand_next_b();
                        u32 r8 = randVal & 0xff;

                        if ((u32)(sub[0x3b] - 0x20) < r8) {
                            *(s32 *)(sub + 0x84) = 0x258;
                        }

                        s32 offset = 0;
                        if (sub[0x40] == 0 && sub[0x41] == 0) {
                            s32 diff = (0xff - (u32)sub[0x3b]) * (s32)r8;
                            s32 val = diff >> 8;
                            if ((val & 1) == 0) {
                                val >>= 1;
                            } else {
                                val = -(val >> 1);
                            }
                            val = val * 300;
                            if (val < 0) {
                                offset = (val + 0x7f) >> 7;
                            } else {
                                offset = val >> 7;
                            }
                        }

                        if (f20 < 1.5f) {
                            *(u32 *)(sub + 0x80) = (randVal & 1) ? 1 : 2;
                            *(s32 *)(sub + 0x88) = 0x468 + offset;
                            *(s32 *)(sub + 0x8c) = 0;
                        } else if (f20 < 1.96f) {
                            if (*(f32 *)(state + 0xa0c) < 0.625f) {
                                *(u32 *)(sub + 0x80) = (randVal & 1) ? 1 : 2;
                                *(s32 *)(sub + 0x88) = 0x468 + offset;
                                *(s32 *)(sub + 0x8c) = 0;
                            } else {
                                *(u32 *)(sub + 0x80) = (randVal & 1) ? 4 : 8;
                                *(s32 *)(sub + 0x8c) = 0x690 + offset;
                                *(s32 *)(sub + 0x88) = 0;
                            }
                        } else if (f20 < 0x1.1999980000000p+1f /* 0x400CCCCC (orig; decimal 2.2 rounds elsewhere) */) {
                            *(u32 *)(sub + 0x80) = (randVal & 1) ? 1 : 2;
                            *(s32 *)(sub + 0x88) = 0x468 + offset;
                            *(s32 *)(sub + 0x8c) = 0;
                        } else {
                            u32 flag = (randVal & 1) ? 4 : 8;
                            u32 lowFlag = (randVal & 2) ? 1 : 2;
                            *(u32 *)(sub + 0x80) = flag | lowFlag;
                            *(s32 *)(sub + 0x8c) = 0x9d8 + offset;
                            *(s32 *)(sub + 0x88) = 0x9d8 + offset;
                        }
                    }
                }
            }
        }
    }
}
