/* @orig func_0017BD40 0x0017BD40 */
#include "ps2types.h"

extern void actor_inbox_remove(void *ctx, s32 index); /* func_0016C9F0 */

/*
 * func_0017BD40
 *
 * Processes up to 4 pairs of command bytes at ctx + 0xB8 + i*2.
 * Updates state fields on the context and calls func_0016C9F0 after
 * handling each recognized command.
 */
void ai_path_handle_inbox(u8 *ctx) {
    s32 i;
    u8 *cmd_ptr;

    cmd_ptr = ctx;
    /* the removal shifts the next command into slot i: only an unknown command advances */
    for (i = 0; i < 4; ) {
        u8 cmd = cmd_ptr[0xB8];
        u8 val;

        if (cmd == 0) {
            return;
        }

        val = cmd_ptr[0xB9];

        if (cmd < 0x17) {
            u8 *s0 = ctx + 0xF0;

            switch (cmd) {
                case 8:
                case 9:
                case 0x10:
                case 0x11:
                case 0x12:
                    i++;
                    cmd_ptr += 2;
                    continue;

                case 0x13:
                    if (val == 0) {
                        *(u32 *)(s0 + 0x64) |= 0x20;
                        *(u32 *)(ctx + 0xD8) = 0;
                    } else {
                        *(u32 *)(s0 + 0x64) &= ~0x20;
                        *(f32 *)(s0 + 0x50) = *(f32 *)(s0 + 0x4C);
                    }
                    break;

                case 0x14:
                case 0x15: {
                    u8 *entry = *(u8 **)s0 + ((u32)val << 5);
                    if (cmd == 0x15) {
                        *(u16 *)(entry + 0x18) |= 1;
                    } else {
                        *(u16 *)(entry + 0x18) &= 0xFFFE;
                    }
                    break;
                }

                case 0x16:
                    break;

                default: {
                    u32 flags = *(u32 *)(s0 + 0x64);
                    flags = (flags & 0xF0FFFFFF) | ((u32)(cmd - 1) << 24);
                    *(u32 *)(s0 + 0x64) = flags;
                    *(s32 *)(s0 + 0x44) = (s16)(u16)val;
                    break;
                }
            }

            actor_inbox_remove(ctx, i);
        } else {
            i++;
            cmd_ptr += 2;
        }
    }
}
