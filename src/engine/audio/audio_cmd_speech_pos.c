/* @orig func_001AC910 0x001AC910 */
#include "ps2types.h"

typedef struct SpeechActorPos {
    u8  pad[0x40];
    f32 x;
    f32 y;
    f32 z;
} SpeechActorPos;

typedef struct SpeechPosPkt {
    u32 header;
    u32 slot_id;
    u32 actor_id;
    s32 x;
    s32 y;
    s32 z;
} SpeechPosPkt;

extern SpeechPosPkt *audio_cmd_alloc(u8 cmd_id); /* func_001ABFB0 */

#define SPEECH_EMITTER_SLOT  (GP32(0x1F28))
#define SPEECH_EMITTER_ID    (GP32(0x1F24))
#define SPEECH_EMITTER_ACTOR ((SpeechActorPos *)GP32(0x1F20))

/* Emits IOP speech-emitter position command (`cmd_id` 0x14 or 0x15) in 12-bit fixed point. */
void audio_cmd_speech_pos(u32 cmd_id_in)
{
    u8 cmd_id = (u8)cmd_id_in;
    SpeechPosPkt *pkt = audio_cmd_alloc(cmd_id);

    if (pkt != NULL) {
        pkt->slot_id = SPEECH_EMITTER_SLOT;
        pkt->actor_id = SPEECH_EMITTER_ID;
        if (SPEECH_EMITTER_ACTOR != NULL) {
            pkt->x = (s32)(SPEECH_EMITTER_ACTOR->x * 4096.0f);
            pkt->y = (s32)(SPEECH_EMITTER_ACTOR->y * 4096.0f);
            pkt->z = (s32)(SPEECH_EMITTER_ACTOR->z * 4096.0f);
        } else {
            pkt->x = 0;
            pkt->y = 0;
            pkt->z = 0;
        }
    }
}
