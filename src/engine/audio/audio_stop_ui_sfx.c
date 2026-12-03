/* @orig func_001AB820 0x001AB820 */
#include "ps2types.h"

extern void *audio_cmd_alloc(s32 opcode); /* func_001ABFB0 */

/**
 * audio_stop_ui_sfx - enqueue audio command 0x21 with play flag 0 to stop UI SFX.
 *
 * 2 callers (func_0018ADD0, func_001B3CD0).
 * @orig func_001AB820
 */
void audio_stop_ui_sfx(void) {
    u8 *cmd = (u8 *)audio_cmd_alloc(0x21);
    if (cmd != NULL) {
        cmd[1] = 0;
        *(u16 *)(cmd + 2) = 0;
        cmd[4] = (u8)-1;
    }
}
