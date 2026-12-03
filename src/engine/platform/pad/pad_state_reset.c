#include "ps2types.h"

typedef struct PadResetView {
    u8          pad_00[0x02];
    volatile u8 connected;       /* +0x02 */
    volatile u8 act_dirty;       /* +0x03 */
    u8          pad_04[0x04];
    u32         unk_08;          /* +0x08 */
    u8          pad_0C[0x0C];
    volatile u8 act_data_0;      /* +0x18 */
    volatile u8 act_data_1;      /* +0x19 */
    u8          pad_1A[0x02];
    u32         small_timeout;   /* +0x1C */
    u32         large_timeout;   /* +0x20 */
    u8          pad_24[0x06];
    u8          has_act;         /* +0x2A */
} PadResetView;

/* Resets connection, actuator, and vibration timeout fields on a PadState. */
void pad_state_reset(PadResetView *state)
{
    state->unk_08 = 0;
    state->has_act = 0;
    state->connected = 0;
    state->act_dirty = 0;
    state->act_data_0 = 0;
    state->act_data_1 = 0;
    state->small_timeout = 0;
    state->large_timeout = 0;
}
