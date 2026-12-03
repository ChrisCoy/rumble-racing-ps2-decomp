/* @orig func_001B9420 0x001B9420 */
#include "ps2types.h"

extern void mpeg_play_movie(u32 flags);
extern void audio_set_pause(s32 paused);
extern void stream_vagm_a_arm(void);
extern s32  stream_slot_open(s32 path_or_id, s32 flags);
extern s32  mpeg_player_create(void); /* original sets $a0=1; callee ignores it */
extern void mpeg_bind_slot(s32 slot, s32 player);
extern void mpeg_player_run_loop(s32 player, s32 cb, s32 cb_arg); /* func_001B9090 */
extern void mpeg_player_destroy(s32 player);
extern void stream_slot_close(s32 handle);

/**
 * Plays an MPEG/FMV movie file: pauses audio, arms the VAGM stream, opens the
 * stream slot, creates/binds an MPEG player, runs the playback loop, and cleans up.
 *
 * @orig func_001B9420
 */
void mpeg_play_file(s32 file_path, s32 cb, s32 cb_arg, u32 flags_in)
{
    u8 flags = (u8)flags_in;
    s32 handle;

    mpeg_play_movie((u32)flags | 1);
    audio_set_pause(0);
    stream_vagm_a_arm();
    handle = stream_slot_open(file_path, 0);
    if (handle != -1) {
        s32 player = mpeg_player_create();
        mpeg_bind_slot(0, player);
        mpeg_player_run_loop(player, cb, cb_arg);
        mpeg_player_destroy(player);
        audio_set_pause(0);
        stream_slot_close(handle);
    }
    audio_set_pause(1);
}
