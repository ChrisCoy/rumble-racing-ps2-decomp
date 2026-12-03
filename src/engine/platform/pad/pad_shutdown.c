#include "ps2types.h"
#include "engine/platform/pad.h"

extern void scePadPortClose(s32 port, s32 slot);
extern void scePadEnd(void);

#define PAD_INITIALIZED (*(volatile u8 *)(ps2_gp - 0x2364))
#define PAD_STATES      ((PadState *)(ps2_gp - 0x2360))

/* Closes any open DualShock pad ports and shuts down libpad. */
void pad_shutdown(void)
{
    if (PAD_INITIALIZED != 0) {
        s32 i;
        for (i = 0; i < 2; i++) {
            if (PAD_STATES[i]._unk_00[0] != 0) {
                scePadPortClose(i, 0);
            }
        }
        scePadEnd();
        PAD_INITIALIZED = 0;
    }
}
