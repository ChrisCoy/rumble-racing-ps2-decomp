/* @orig func_0017F0D0 0x0017F0D0 */
#include "ps2types.h"

/* Sibling-call tail jump matches the original frameless j vu0_upload_microcode. */
#pragma GCC optimize ("optimize-sibling-calls")

extern void vu0_upload_microcode(void); /* func_0017F080 */

/*
 * vu0_sys_init (@orig func_0017F0D0)
 *
 * Initializes VU0 microcode during game_mode_init.
 */
void vu0_sys_init(void)
{
    vu0_upload_microcode();
}
