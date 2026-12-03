#include "ps2types.h"

extern void audio_cmd_alloc(s32 cmd_id);     /* func_001ABFB0 */
extern void audio_engine_slots_reset(void);  /* func_001ACB90 */

/* Emits IOP audio command 0x0F (unload engine banks) and resets engine bank slot allocator. */
void audio_reset_engine_banks(void)
{
    audio_cmd_alloc(0xF);
    audio_engine_slots_reset();
}
