/* @orig func_0010BF20 0x0010BF20 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern void sceSifExitCmd(void);

/*
 * Global variable at 0x001DBF78:
 * lui $v0, 0x1E
 * sw $zero, -0x4088($v0) -> 0x001E0000 - 0x4088 = 0x001DBF78
 */
extern s32 D_001DBF78;

/*
 * Calls func_0010B918 and clears global variable D_001DBF78 to 0.
 */
void sceSifExitRpc(void) {
    sceSifExitCmd();
    D_001DBF78 = 0;
}
