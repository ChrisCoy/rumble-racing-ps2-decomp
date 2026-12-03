/* @orig func_001B88E0 0x001B88E0 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern s64 timer_elapsed(s32 index); /* func_00163E60 */
extern s32 mpeg_get_stream_state(void *); /* func_001075A8 */
extern s32 sceMpegGetPicture(void *, void *, u32); /* func_00107490 */
extern void audio_update(void); /* func_001AB5F0 */
extern void mpeg_draw_frame(void *, u32, u32); /* func_001B7DE0 */
extern void fmv_dma_kick(void *); /* func_001A7EB0 */
extern void fmv_dma_wait(void *); /* func_001A7F60 */
extern void mpeg_player_stop(void *); /* func_001B8790 */

/*
 * Global array of 8 pointers (at -0x45d4($gp))
 */
extern void **D_001ED11C;

/*
 * Structure mapped onto entries accessed at offset 0x001DD800 relative to base pointer.
 * Note the address calculations:
 * 0x1e0000 - 0x2790 = 0x1dd870
 * 0x1d0000 + 0xd898 = 0x1dd898
 * 0x1e0000 - 0x2760 = 0x1dd8a0
 * 0x1e0000 - 0x2768 = 0x1dd898
 * 0x1e0000 - 0x278e = 0x1dd872
 * 0x1d0000 + 0xd810 = 0x1dd810
 * 0x1e0000 - 0x278f = 0x1dd871
 * 0x1e0000 - 0x275c = 0x1dd8a4
 * 0x1e0000 - 0x27e8 = 0x1dd818
 * 0x1e0000 - 0x278c = 0x1dd874
 * 0x1e0000 - 0x27f0 = 0x1dd810
 * 0x1e0000 - 0x27ec = 0x1dd814
 * 0x1d0000 + 0xd85c = 0x1dd85c
 */
typedef struct EntryState {
    u32 unk_00;          /* 0x1dd810 */
    u32 unk_04;          /* 0x1dd814 */
    s32 unk_08;          /* 0x1dd818 */
    u8 pad_0c[0x44];
    u8 unk_50[0x14];     /* 0x1dd85c */
    u8 unk_64;           /* 0x1dd870 */
    u8 unk_65;           /* 0x1dd871 */
    u8 unk_66;           /* 0x1dd872 */
    u8 pad_67;
    s32 unk_68;          /* 0x1dd874 */
    u8 pad_6c[0x20];
    u64 lastTime;        /* 0x1dd898 */
    f32 interval;        /* 0x1dd8a0 */
    s32 count;           /* 0x1dd8a4 */
} EntryState;

/**
 * func_001B88E0 - Polls and updates up to 8 active entries/devices.
 * Checks elapsed time against an interval, and performs status checks,
 * state resets, or step updates.
 */
void mpeg_player_update_all(void) {
    s32 i;

    for (i = 0; i < 8; i++) {
        u8 *base = (u8 *)D_001ED11C[i];

        if (base == NULL) {
            continue;
        }

        /* 0x1dd870 */
        if (*(u8 *)(base + 0x1dd870) == 0) {
            continue;
        }

        {
            u64 prevTime = *(u64 *)(base + 0x1dd898);
            u64 now = timer_elapsed(0);
            s32 diff = (s32)(now - prevTime);
            f32 elapsed = (f32)diff * 3.390842e-09f;

            if (elapsed < *(f32 *)(base + 0x1dd8a0)) {
                continue;
            }
        }

        *(u64 *)(base + 0x1dd898) = timer_elapsed(0);

        if (*(u8 *)(base + 0x1dd872) != 0) {
            *(u8 *)(base + 0x1dd871) = 1;
            mpeg_player_stop(base);
        } else if (mpeg_get_stream_state(base + 0x1dd810) != 0) {
            *(u8 *)(base + 0x1dd871) = 1;
            mpeg_player_stop(base);
        } else {
            s32 ret = sceMpegGetPicture(base + 0x1dd810, base, 0x38000);
            if (ret >= 0) {
                audio_update();
                *(s32 *)(base + 0x1dd8a4) += 1;

                if (*(s32 *)(base + 0x1dd818) == 0 && *(s32 *)(base + 0x1dd874) == -1) {
                    mpeg_draw_frame(base, *(u32 *)(base + 0x1dd810), *(u32 *)(base + 0x1dd814));
                }

                fmv_dma_kick(base + 0x1dd85c);
                fmv_dma_wait(base + 0x1dd85c);
            }
        }
    }
}
