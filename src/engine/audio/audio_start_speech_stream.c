#include "ps2types.h"

extern s32 D_00001ACC; /* audio enabled flag */
extern s32 D_00001FE0; /* speech stream active flag (D_001F36D0) */

extern void audio_iop_sync_ctrl(void);               /* func_001AC700 */
extern void audio_iop_send_ctrl(u32 cmd, u32 arg);   /* func_001B62A0 */
extern void audio_submit_speech_chunk(s32 initial);  /* func_001ACB30 */
extern void audio_cmd_alloc(s32 cmd_id);             /* func_001ABFB0 */

/* Starts IOP speech streaming: syncs control, sets active flag, submits initial chunk & cmd 11. */
void audio_start_speech_stream(void)
{
    if (D_00001ACC != 0) {
        audio_iop_sync_ctrl();
        audio_iop_send_ctrl(4, 0);
        D_00001FE0 = 1;
        audio_submit_speech_chunk(1);
        audio_cmd_alloc(11);
    }
}
