#include "ps2types.h"

extern void audio_iop_shutdown(void); /* func_001B6240 */
extern void audio_cmd_alloc(s32 cmd_id); /* func_001ABFB0 */
extern u32 D_001F31BC;                   /* audio enabled flag ($gp+0x1ACC) */

/* Shuts down the IOP audio bridge, emits pause/stop cmd 5, and clears audio-enabled. */
void audio_shutdown(void)
{
    audio_iop_shutdown();
    audio_cmd_alloc(5);
    D_001F31BC = 0;
}
