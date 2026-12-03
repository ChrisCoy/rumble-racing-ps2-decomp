#include "ps2types.h"

extern s32 D_001F31BC;                /* audio enabled flag ($gp+0x1ACC) */
extern void audio_cmd_alloc(s32 cmd); /* func_001ABFB0 */
extern void audio_flush(void);        /* func_001ACC00 */

/* Emits IOP audio sync command 0x20 and immediately flushes the command buffer. */
void audio_cmd_sync_and_flush(void)
{
    if (D_001F31BC != 0) {
        audio_cmd_alloc(0x20);
        audio_flush();
    }
}
