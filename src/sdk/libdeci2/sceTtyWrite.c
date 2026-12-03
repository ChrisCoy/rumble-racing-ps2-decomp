/* @orig func_0010A8E0 0x0010A8E0 */
#include "ps2types.h"

/*
 * func_0010A8E0 (sceTtyWrite)
 * Writes characters to TTY buffer with newline (\n -> \r\n) expansion,
 * disabling interrupts during buffer preparation and sending via socket.
 */

extern s32 sceDeci2ReqSend(s32 socket, s32 code);
extern void sceDeci2Poll(s32 socket);

extern s32 D_001F7110;
extern s32 D_001F7114;
extern s32 D_001F711C;
extern u8* D_001F7120;
extern u8 D_201F7140[];

s32 sceTtyWrite(const u8 *buf, s32 len) {
    u8 *dst;
    u8 *packet;
    s32 out_count;
    s32 written;
    u32 status;

    out_count = 0;
    written = 0;

    if (D_001F711C != 0) {
        return -1;
    }

    len--;
    do {
        __asm__ volatile(".word 0x42000039");
        __asm__ volatile(".word 0x0000040f");
        __asm__ volatile("mfc0 %0, $12" : "=r"(status));
    } while (status & 0x10000);

    packet = (u8 *)0x201F7140;
    D_001F7120 = packet;
    D_001F711C = 1;

    dst = packet + 0xC;

    while (len != -1) {
        if (*buf == '\n') {
            *dst++ = '\r';
            out_count++;
            if (out_count >= 0x100) {
                break;
            }
        }
        *dst++ = *buf++;
        out_count++;
        written++;
        if (out_count >= 0x100) {
            break;
        }
        len--;
    }

    D_001F7114 = out_count + 0xC;
    *(u16 *)packet = (u16)D_001F7114;

    if (sceDeci2ReqSend(D_001F7110, (s8)packet[7]) < 0) {
        D_001F711C = 0;
        __asm__ volatile(".word 0x42000038");
        return -1;
    }

    while (D_001F711C != 0) {
        sceDeci2Poll(D_001F7110);
    }
    __asm__ volatile(".word 0x42000038");

    return written;
}
