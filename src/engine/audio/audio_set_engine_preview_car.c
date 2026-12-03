#include "ps2types.h"

extern u8 *audio_cmd_alloc(s32 cmd_id); /* func_001ABFB0 */
extern void audio_update_listeners(void); /* func_001AD500 */

extern u32 D_001F31CC; /* engine preview flag B ($gp+0x1ADC) */
extern u32 D_001F31C8; /* engine preview flag A ($gp+0x1AD8) */
extern u8  D_001F36C2; /* selected engine preview car index */

/* Queues IOP audio command 0x1F for engine preview `car_idx` and refreshes engine state. */
void audio_set_engine_preview_car(u8 car_idx)
{
    u8 *pkt = audio_cmd_alloc(0x1f);
    if (pkt != NULL) {
        pkt[1] = car_idx;
        D_001F31CC = 1;
        D_001F31C8 = 1;
        D_001F36C2 = car_idx;
        audio_update_listeners();
    }
}
