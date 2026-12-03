/* @orig func_0010B918 0x0010B918 */
#include "ps2types.h"

/* Extern declarations for unknown callees and global variables */
extern void DisableDmac(s32);
extern void RemoveDmacHandler(s32, u32);

extern u32 D_001F7514;
extern u32 D_001DBF74;

/*
 * func_0010B918 (sceSifExitCmd)
 * Unregisters the SIF command DMAC handler (channel 5) and resets the init flag.
 */
void sceSifExitCmd(void) {
    DisableDmac(5);
    RemoveDmacHandler(5, D_001F7514);
    D_001DBF74 = 0;
}
