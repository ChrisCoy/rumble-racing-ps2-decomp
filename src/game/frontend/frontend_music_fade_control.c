/* @orig func_001A5130 0x001A5130 */
#include "ps2types.h"

extern void audio_set_ch2_volume(s32 vol);
extern s32  stream_music_is_active(void);
extern void stream_music_start(s32 track_id);

extern u8 D_0022A03E;    /* music enabled setting */
extern void *D_001F28FC; /* frontend state */

typedef struct FrontendMusicFade {
    u8  _pad_00[0x20];
    s16 timer;    /* 0x20: fade frames (0..120) */
    s8  fade_dir; /* 0x22: 1 = fade in, -1 = fade out, 0 = idle */
} FrontendMusicFade;

/* Starts or fades out the frontend menu music stream based on dir (+1 fade in, -1 fade out). */
void frontend_music_fade_control(s32 dir)
{
    FrontendMusicFade *fe;

    if (dir == 1) {
        if (D_0022A03E != 0) {
            fe = (FrontendMusicFade *)D_001F28FC;
            if (fe->fade_dir == 0) {
                fe->timer = 0;
                audio_set_ch2_volume(1);
            }

            if ((u8)stream_music_is_active() == 0) {
                audio_set_ch2_volume(1);
                stream_music_start(0);
            }

            ((FrontendMusicFade *)D_001F28FC)->fade_dir = 1;
        }
    } else if (dir == -1) {
        if (D_0022A03E != 0) {
            fe = (FrontendMusicFade *)D_001F28FC;
            if (fe->fade_dir == 0) {
                fe->timer = 0x78;
            }
            ((FrontendMusicFade *)D_001F28FC)->fade_dir = -1;
        }
    }
}
