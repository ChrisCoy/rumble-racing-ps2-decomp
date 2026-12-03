/* @orig func_001268E0 0x001268E0 */
#include "ps2types.h"

extern s32 math_rand_next_b(void);
extern void script_bind_vars(void);

#define SCRIPT_VARS    ((s32 *)GP32(0xAD0))
#define SCRIPT_RAND    ((s32 *)GP32(0xAD4))
#define SCRIPT_TIMERS  ((s32 *)GP32(0xAD8))
#define SCRIPT_FLAGS   ((s32 *)GP32(0xADC))

/* Initializes the race script VM tables (random seeds, flags, and 32 cooldown timers). */
void script_vm_init(void) {
    s32 i;

    SCRIPT_VARS[4] = math_rand_next_b() % 1000;
    SCRIPT_VARS[5] = math_rand_next_b() % 1000;
    SCRIPT_VARS[6] = math_rand_next_b() % 1000;
    SCRIPT_VARS[7] = math_rand_next_b() % 1000;

    for (i = 0; i < 32; i++) {
        SCRIPT_RAND[i] = math_rand_next_b() % 1000;
    }

    for (i = 0; i < 100; i += 2) {
        SCRIPT_FLAGS[i] = 0;
        SCRIPT_FLAGS[i + 1] = 0;
    }

    for (i = 0; i < 32; i += 2) {
        SCRIPT_TIMERS[i] = -10;
        SCRIPT_TIMERS[i + 1] = -10;
    }

    script_bind_vars();
    GP8(-0x1594) = 0;
}
