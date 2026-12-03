/* @orig func_00104F18 0x00104F18 */
#include "ps2types.h"

extern u32 D_001DB510[];
extern u32 D_001DB624;

/* Sends a command to the PS2 IPU command register and records the matching command entry. */
void _sendIpuCommand(u32 command)
{
    u32 index = command >> 28;

    *(volatile u32 *)0x10002000 = command;
    D_001DB624 = D_001DB510[index];
}
