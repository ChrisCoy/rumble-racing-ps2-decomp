#include "ps2types.h"

extern u32 D_001EF9B4;

/*
 * stream_request_music_restart (@orig func_001264A0)
 *
 * Sets the stream-music restart flag checked by stream_update.
 */
void stream_request_music_restart(void)
{
    D_001EF9B4 = 1;
}
