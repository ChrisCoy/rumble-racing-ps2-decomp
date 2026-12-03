/* @orig func_001001E0 0x001001E0 */
#include "ps2types.h"

/* Resets VIF1/GIF/VU0 and sends 2 init qwords from 0x001DB4A0 to VIF1 FIFO. */
void sceGsResetPath(void) {
    *(volatile u32 *)0x10003C10u = 1;
    *(volatile u32 *)0x10003C20u = 2;
    ps2_sync_l();
    ps2_ctc2_vi28(ps2_cfc2_vi28() | 0x200u);
    ps2_sync_p();
    ps2_copy_qword(0x10005000u, 0x001DB4A0u);
    ps2_copy_qword(0x10005000u, 0x001DB4B0u);
    *(volatile u32 *)0x10003000u = 1;
}
