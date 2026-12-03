#include "ps2types.h"
#include "game/actor.h"

/* The original reaches its callee with a frameless tail jump (`j`); the build disables sibling calls
   globally, so enable them here: callees then run at the original stack depth. */
#pragma GCC optimize ("optimize-sibling-calls")

extern void audio_cmd_speech_pos(s32 cmd_id); /* func_001AC910 */

extern Actor *D_00001F20; /* active speech emitter actor */
extern s32    D_00001F24; /* emitter actor->id */
extern s32    D_00001F28; /* emitter voice slot/id (-1 = none) */

/* Binds (or clears if id == -1) the 3D speech emitter actor and sends cmd 0x14. */
void audio_set_speech_emitter(s32 id, Actor *actor)
{
    D_00001F28 = id;
    if (id == -1) {
        D_00001F24 = -1;
        D_00001F20 = NULL;
    } else if (actor != NULL) {
        D_00001F20 = actor;
        D_00001F24 = actor->id;
    }
    audio_cmd_speech_pos(0x14);
}
