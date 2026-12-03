#include "ps2types.h"

extern void audio_3d_channel_stop_all(void); /* func_001ADB70 */
extern void audio_cmd_alloc(s32 cmd_id);     /* func_001ABFB0 */
extern u32 D_00001AD0;

/* Stops all active 3D audio channels, emits reset command 0x11, and clears D_00001AD0. */
void audio_3d_reset_all(void)
{
    audio_3d_channel_stop_all();
    audio_cmd_alloc(0x11);
    D_00001AD0 = 0;
}
