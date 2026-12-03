/* @orig func_00175210 0x00175210 */
#include "ps2types.h"

/*
 * External function declarations
 */
extern s32 ctos_pick_cue(s32 a0, s32 a1);
extern void stream_voice_enqueue(s32 a0, void *a1, s32 a2);

/*
 * Global variables / arrays accessed via gp offsets or absolute addresses
 */
extern s32 D_001F2270;          /* gp + 0xb80: vehicle / racer count */
extern void *D_001F2280[];      /* gp + 0xb90: racer pointers array (sorted standings) */
extern s8 D_001F2145;           /* gp + 0xa55: race state / flags */
extern s32 D_001F22B8;          /* gp + 0xbc8: race timer / ticks */
extern void *D_001F21C0;        /* gp + 0xad0: game mode context pointer */
extern s32 D_001F21D0;          /* gp + 0xae0: active racers count */
extern void *D_001F22A0[];      /* gp + 0xbb0: active racer pointers */
extern u8 D_001F22D0[];         /* gp + 0xbe0: track / vehicle progress table */
extern u8 D_00228640[];         /* 0x228640: waypoint / lap distance table */

/*
 * func_00175210
 *
 * Sorts racer positions / standings based on race mode and current track progress,
 * updates racer position history and elapsed times, and triggers commentator /
 * audio announcements when positions change or overtake thresholds are crossed.
 */
void race_update_standings(s32 deltaTime) {
    void *stackRacers[8];
    s32 i;
    s32 j;
    s32 k;

    /* Insertion sort racers from D_001F2280 into stackRacers */
    for (i = 0; i < D_001F2270; i++) {
        u8 *curRacer = (u8 *)D_001F2280[i];
        u8 curStatus = curRacer[0xc6];
        s32 curRank = (s8)curRacer[0xf0];
        s32 curScore = *(s32 *)&curRacer[0x10c];
        s32 curMetric = 0;

        if (curStatus == 1) {
            u8 *idxPtr = *(u8 **)&curRacer[0x158];
            u32 entryIdx = (u32)(*idxPtr);
            curMetric = *(s32 *)&D_001F22D0[entryIdx * 92 + 0x4c];
        }

        if (curScore != 0) {
            u32 wpIdx = (u32)curRacer[0x137];
            u8 *wpEntry = &D_00228640[wpIdx * 24];
            s32 mult = *(s32 *)&wpEntry[8];
            if (mult != 0) {
                u8 bVal = wpEntry[4];
                curScore = mult * 12;
                if (bVal != 0) {
                    curRank = (s32)bVal - 1;
                }
            }
        }

        /* Find insertion position j */
        for (j = 0; j < i; j++) {
            u8 *otherRacer = (u8 *)stackRacers[j];
            u8 otherStatus = otherRacer[0xc6];
            s32 otherRank = (s8)otherRacer[0xf0];
            s32 otherScore = *(s32 *)&otherRacer[0x10c];
            s32 otherMetric = 0;

            if (otherStatus == 1) {
                u8 *otherIdxPtr = *(u8 **)&otherRacer[0x158];
                u32 otherEntryIdx = (u32)(*otherIdxPtr);
                otherMetric = *(s32 *)&D_001F22D0[otherEntryIdx * 92 + 0x4c];
            }

            if (*(s32 *)((u8 *)D_001F21C0 + 0x28) == 1) {
                if (otherMetric < curMetric) {
                    break;
                }
                if (otherMetric == curMetric && curScore < otherScore) {
                    break;
                }
            } else if (otherScore == 0) {
                if (curScore != 0) {
                    break;
                }
                if (*(s16 *)&otherRacer[0xf2] < *(s16 *)&curRacer[0xf2]) {
                    break;
                }
                if (*(s16 *)&otherRacer[0xf2] <= *(s16 *)&curRacer[0xf2]) {
                    if (*(s32 *)&otherRacer[0xfc] < *(s32 *)&curRacer[0xfc]) {
                        break;
                    }
                    if (*(s32 *)&curRacer[0xfc] == *(s32 *)&otherRacer[0xfc] && curRank < otherRank) {
                        break;
                    }
                }
            } else {
                if (otherScore != 0) {
                    u32 otherWpIdx = (u32)otherRacer[0x137];
                    u8 *otherWpEntry = &D_00228640[otherWpIdx * 24];
                    s32 otherMult = *(s32 *)&otherWpEntry[8];
                    if (otherMult != 0) {
                        u8 otherBVal = otherWpEntry[4];
                        otherScore = otherMult * 12;
                        if (otherBVal != 0) {
                            otherRank = (s32)otherBVal - 1;
                        }
                    }
                }

                if (curScore != 0) {
                    if (curScore < otherScore) {
                        break;
                    }
                    if (otherScore == curScore && curRank <= otherRank) {
                        break;
                    }
                }
            }
        }

        /* Shift elements right to make room for insertion */
        for (k = i; k > j; k--) {
            stackRacers[k] = stackRacers[k - 1];
        }
        stackRacers[j] = curRacer;
    }

    /* Update racer position records and copy back to D_001F2280 */
    for (i = 0; i < D_001F2270; i++) {
        u8 *racer = (u8 *)stackRacers[i];
        if (i == (s8)racer[0xf0]) {
            *(s32 *)&racer[0xf4] += deltaTime;
        } else {
            racer[0xf1] = racer[0xf0];
            *(s32 *)&racer[0xf8] = *(s32 *)&racer[0xf4];
            racer[0xf0] = (s8)i;
            *(s32 *)&racer[0xf4] = 0;
        }
        D_001F2280[i] = racer;
    }

    /* Check audio triggers and commentator events */
    if (D_001F2145 < 0 && D_001F2270 > 1 && D_001F22B8 > 36000 && *(s32 *)((u8 *)D_001F21C0 + 0x28) == 0) {
        for (i = 0; i < D_001F21D0; i++) {
            u8 *activeRacer = (u8 *)D_001F22A0[i];
            if (*(s32 *)&activeRacer[0x10c] == 0) {
                s32 soundId = -1;
                s8 rankNow = (s8)activeRacer[0xf0];
                s8 rankPrev = (s8)activeRacer[0xf1];
                s32 timeInPos = *(s32 *)&activeRacer[0xf4];
                s32 timeInPrevPos = *(s32 *)&activeRacer[0xf8];

                if (rankNow < rankPrev && timeInPos > 1200 && timeInPos < 3600 && timeInPrevPos > 3600) {
                    soundId = ctos_pick_cue(0x4a, 8);
                } else if (rankPrev < rankNow && timeInPos > 1200 && timeInPos < 3600 && timeInPrevPos > 3600) {
                    soundId = ctos_pick_cue(0x49, 30);
                }

                if (soundId >= 0) {
                    stream_voice_enqueue(soundId, activeRacer, 0);
                }
            }
        }

        /* Leader & last-place commentary checks */
        {
            u8 *leader = (u8 *)D_001F2280[0];
            if (leader[0xc6] == 1 && *(s32 *)&leader[0xf4] > 6000) {
                s32 soundId = ctos_pick_cue(0x37, 18);
                if (soundId >= 0) {
                    stream_voice_enqueue(soundId, leader, 1);
                    return;
                }
            } else {
                u8 *tailRacer = (u8 *)D_001F2280[D_001F2270 - 1];
                if (tailRacer[0xc6] == 1 && *(s32 *)&tailRacer[0xf4] > 6000) {
                    s32 soundId = ctos_pick_cue(0x38, 45);
                    if (soundId >= 0) {
                        stream_voice_enqueue(soundId, tailRacer, 1);
                    }
                }
            }
        }
    }
}
