/* @orig func_00177800 0x00177800 */
#include "ps2types.h"

// Forward declarations of callees
extern f32 race_units_to_feet(s32 count); /* func_001777B0 */
extern u32 math_rand_next_b(void); /* func_00127E70 */
extern s64 race_dist_to_nearest_player(s32 param_1); /* func_00175A10 */

// GP-relative / address-named globals resolved at link time
extern s32 D_00000B80; // gp[0xb80]
extern s32 D_00000AE0; // gp[0xae0]
extern u8 *D_00000BB0; // gp[0xbb0]
extern u8 *D_00000BB4; // gp[0xbb4]
extern s32 D_00000BC8; // gp[0xbc8]
extern u8 D_00000A80[]; // gp[0xa80]
extern u8 D_FFFF9590[]; // gp[-0x6a70]
extern struct { u8 pad[0x24]; s32 flag; } *D_00000AD0; // gp[0xad0]

/*
 * Evaluates route/node options for an entity, checking flags, game conditions,
 * and track state to pick the best branch index or fallback return code.
 */
s32 ai_pick_next_track_branch(u8 *param_1, s32 param_2) {
    u8 *racer;
    u8 *node_base;
    u8 *curr_node;
    f32 f20;
    s32 scores[2];
    s32 i;
    s32 best_score;
    s32 best_idx;

    racer = *(u8 **)(param_1 + 0x158);
    node_base = *(u8 **)(racer + 0x10);
    curr_node = node_base + (param_2 << 5);

    if (*(s16 *)(curr_node + 0x16) == -1) {
        return *(s16 *)(curr_node + 0x14);
    }

    f20 = race_units_to_feet((s32)race_dist_to_nearest_player((s32)param_1));

    for (i = 0; i < 2; i++) {
        s16 next_id = *(s16 *)(curr_node + 4 + 0x10 + i * 2);

        if (next_id == -1) {
            scores[i] = -4;
        } else if (next_id == param_2 || next_id == *(s16 *)(racer + 0x4e)) {
            scores[i] = -2;
        } else if (next_id == *(s16 *)(racer + 0x4c)) {
            scores[i] = -1;
        } else {
            u8 *target_node = node_base + (next_id << 5) + 4;
            u16 flags = *(u16 *)(target_node + 0x14);

            if ((flags & 1) != 0) {
                u8 r3e = *(u8 *)(racer + 0x3e);
                u8 r3f = *(u8 *)(racer + 0x3f);
                s32 need_player_check = 0;
                s32 allowed = 0;

                if (r3e == 0) {
                    if (r3f == 2) {
                        /* LAB_00177970 */
                        if (*(u8 *)(racer + 0x40) != 0 || *(u8 *)(racer + 0x41) != 0) {
                            allowed = 1;
                        } else {
                            s32 half = (D_00000B80 >= 0) ? (D_00000B80 >> 1) : ((D_00000B80 + 1) >> 1);
                            if (*(s8 *)(param_1 + 0xf0) < half) {
                                need_player_check = 1;
                            }
                        }
                    } else if (r3f == 1) {
                        /* LAB_00177950 */
                        if (*(u8 *)(racer + 0x40) != 0 || *(u8 *)(racer + 0x41) != 0) {
                            need_player_check = 1;
                        }
                    }
                } else if (r3e == 1) {
                    if (r3f == 2) {
                        /* LAB_00177A20 */
                        s32 half = (D_00000B80 >= 0) ? (D_00000B80 >> 1) : ((D_00000B80 + 1) >> 1);
                        if (*(s8 *)(param_1 + 0xf0) < half) {
                            allowed = 1;
                        } else {
                            need_player_check = 1;
                        }
                    } else if (r3f == 1) {
                        /* LAB_00177970 */
                        if (*(u8 *)(racer + 0x40) != 0 || *(u8 *)(racer + 0x41) != 0) {
                            allowed = 1;
                        } else {
                            s32 half = (D_00000B80 >= 0) ? (D_00000B80 >> 1) : ((D_00000B80 + 1) >> 1);
                            if (*(s8 *)(param_1 + 0xf0) < half) {
                                need_player_check = 1;
                            }
                        }
                    } else {
                        /* LAB_00177950 */
                        if (*(u8 *)(racer + 0x40) != 0 || *(u8 *)(racer + 0x41) != 0) {
                            need_player_check = 1;
                        }
                    }
                } else {
                    /* r3e == 2 (or other): LAB_00177A50 */
                    if (r3f == 2) {
                        allowed = 1;
                    } else if (r3f == 1) {
                        /* LAB_00177A20 */
                        s32 half = (D_00000B80 >= 0) ? (D_00000B80 >> 1) : ((D_00000B80 + 1) >> 1);
                        if (*(s8 *)(param_1 + 0xf0) < half) {
                            allowed = 1;
                        } else {
                            need_player_check = 1;
                        }
                    } else {
                        /* LAB_00177950 */
                        if (*(u8 *)(racer + 0x40) != 0 || *(u8 *)(racer + 0x41) != 0) {
                            need_player_check = 1;
                        }
                    }
                }

                if (need_player_check) {
                    /* LAB_001779B0 */
                    if (D_00000AE0 > 0 &&
                        (s8)D_00000BB0[0xf0] < *(s8 *)(param_1 + 0xf0) &&
                        (D_00000AE0 < 2 || (s8)D_00000BB4[0xf0] < *(s8 *)(param_1 + 0xf0))) {
                        allowed = 1;
                    }
                }

                if (!allowed) {
                    scores[i] = -3;
                    continue;
                }
            }

            s32 score = (s32)(u16)math_rand_next_b();

            if ((flags & 0x400) != 0) {
                score = 1;
                if (*(f32 *)(param_1 + 0xd8) > *(f32 *)(param_1 + 0x114) * 93.8666f * 0.0008f * 0.7f) {
                    score = 0xfff0;
                    if ((*(u32 *)(param_1 + 0x120) & 0x40) != 0) {
                        s32 j;
                        for (j = 0; j < (s32)*(u8 *)(param_1 + 0x136); j++) {
                            if (*(s8 *)(param_1 + 0x138 + j * 8) == 6) {
                                if (*(s32 *)(param_1 + 0x13c + j * 8) > 36000) {
                                    score = 1;
                                }
                                break;
                            }
                        }
                    }
                }
            }

            if ((flags & 0x20) != 0) {
                u8 val = D_00000A80[2 + (*(u8 *)(param_1 + 0x137) << 3)];
                u8 code = D_FFFF9590[0xc + val * 28];
                if (code == 1 || code == 10) {
                    scores[i] = 0xffff;
                } else {
                    scores[i] = 0;
                }
                continue;
            }

            if ((flags & 0x40) != 0) {
                if (*(u8 *)(racer + 0x40) == 0 && *(u8 *)(racer + 0x41) == 0) {
                    s32 half = (D_00000B80 >= 0) ? (D_00000B80 >> 1) : ((D_00000B80 + 1) >> 1);
                    if (*(u8 *)(racer + 0x3d) >= half) {
                        score = 0xfffe;
                        if (*(u8 *)(racer + 0x3e) != 0 && D_00000BC8 > 0x3840) {
                            if (D_00000AE0 < 0 || f20 >= -150.0f) {
                                if (*(u8 *)(racer + 0x3e) == 2) {
                                    u8 r3f = *(u8 *)(racer + 0x3f);
                                    if (r3f == 2) {
                                        score = 1;
                                    } else if (r3f == 1) {
                                        if (*(s16 *)(param_1 + 0xf2) > 0) score = 1;
                                    } else if (r3f == 0) {
                                        if (*(s16 *)(param_1 + 0xf2) > 1) score = 1;
                                    }
                                }
                            } else {
                                score = 1;
                            }
                        }
                        scores[i] = score;
                        continue;
                    }
                }
                score = 1;
                if (*(u8 *)(racer + 0x3e) == 0 && D_00000BC8 > 0x3840 && D_00000AE0 > 0 && f20 > 500.0f) {
                    score = 0xfffe;
                }
                scores[i] = score;
                continue;
            }

            if ((flags & 0x80) != 0) {
                if (*(u8 *)(racer + 0x40) == 0 && *(u8 *)(racer + 0x41) == 0) {
                    s32 half = (D_00000B80 >= 0) ? (D_00000B80 >> 1) : ((D_00000B80 + 1) >> 1);
                    if (*(u8 *)(racer + 0x3d) >= half) {
                        score = 1;
                        if (*(u8 *)(racer + 0x3e) != 0 && D_00000BC8 > 0x3840) {
                            if (D_00000AE0 < 0 || f20 >= -150.0f) {
                                if (*(u8 *)(racer + 0x3e) == 2) {
                                    u8 r3f = *(u8 *)(racer + 0x3f);
                                    if (r3f == 2) {
                                        score = 0xfffe;
                                    } else if (r3f == 1) {
                                        if (*(s16 *)(param_1 + 0xf2) > 0) score = 0xfffe;
                                    } else if (r3f == 0) {
                                        if (*(s16 *)(param_1 + 0xf2) > 1) score = 0xfffe;
                                    }
                                }
                            } else {
                                score = 0xfffe;
                            }
                        }
                    } else {
                        score = 0xfffe;
                        if (*(u8 *)(racer + 0x3e) == 0 && D_00000BC8 > 0x3840 && D_00000AE0 >= 0 && f20 > 500.0f) {
                            score = 1;
                        }
                    }
                } else {
                    score = 0xfffe;
                    if (*(u8 *)(racer + 0x3e) == 0 && D_00000BC8 > 0x3840 && D_00000AE0 >= 0 && f20 > 500.0f) {
                        score = 1;
                    }
                }

                if (score == 1) {
                    scores[i] = score;
                    continue;
                }
            }

            if ((flags & 8) == 0 || D_00000AD0->flag == 0) {
                if ((flags & 8) != 0 && D_00000AD0->flag == 0) {
                    score = 0;
                }
                if ((flags & 4) == 0) {
                    // pass
                } else {
                    goto adjust_score;
                }
            } else {
            adjust_score:
                if (*(u8 *)(racer + 0x3e) == 2) {
                    score += (D_00000B80 - *(u8 *)(racer + 0x3d)) * 0x800 + 0xc000;
                } else if (*(u8 *)(racer + 0x3e) == 1) {
                    score += (D_00000B80 - *(u8 *)(racer + 0x3d)) * 0x1000 + 0x8000;
                } else if (*(u8 *)(racer + 0x3e) == 0) {
                    if (*(u8 *)(racer + 0x3f) == 0) {
                        scores[i] = 0;
                        continue;
                    }
                    score -= *(u8 *)(racer + 0x3d) * 0xf00 + 0x8000;
                }

                if ((flags & 0x80) != 0) {
                    score = 2;
                    if (*(u8 *)(racer + 0x3d) < 3) {
                        score = 0xffff;
                    }
                } else {
                    if (*(u8 *)(racer + 0x40) != 0 || *(u8 *)(racer + 0x41) != 0) {
                        score = 0xffff;
                    }
                }
            }

            if (score > 0xffff) {
                score = 0xffff;
            }
            if (score < 0) {
                score = 0;
            }

            scores[i] = score;
        }
    }

    best_score = -4;
    best_idx = -1;

    for (i = 0; i < 2; i++) {
        s32 cur = scores[i];
        if (cur > -2 && cur >= best_score) {
            if (best_score != cur || (math_rand_next_b() & 1) == 0) {
                best_score = cur;
                best_idx = i;
            }
        }
    }

    if (best_idx < 0) {
        if (best_score == -4) {
            return -2;
        }
        return -1;
    }

    return *(s16 *)(curr_node + 4 + 0x10 + best_idx * 2);
}
