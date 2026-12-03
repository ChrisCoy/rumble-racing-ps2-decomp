#include "ps2types.h"

extern void audio_set_pause(s32 paused);       /* func_001ABF60 */
extern void audio_iop_reset_stream_ptrs(void); /* func_001B67D0 */
extern void audio_reset_engine_banks(void);    /* func_001ACBA0 */
extern void audio_3d_reset_all(void);          /* func_001AD840 */
extern void audio_flush(void);                 /* func_001ACC00 */

/* Resets all race audio state (unpause, reset engine banks & 3D channels, flush). */
void audio_reset_race_state(void)
{
    audio_set_pause(0);
    audio_iop_reset_stream_ptrs();
    audio_reset_engine_banks();
    audio_3d_reset_all();
    audio_flush();
}
