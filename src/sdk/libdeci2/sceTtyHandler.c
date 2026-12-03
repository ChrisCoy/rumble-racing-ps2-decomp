/* @orig func_0010A748 0x0010A748 */
#include "ps2types.h"

struct TtyChannel {
    s32 socket;      /* 0x00 */
    s32 write_len;   /* 0x04 */
    s32 read_len;    /* 0x08 */
    s32 unk_0c;      /* 0x0C */
    void *write_buf; /* 0x10 */
    u8 *read_buf;    /* 0x14 */
    void *dev;       /* 0x18 */
};

struct TtyDev {
    u8 pad[0x0C];
    u8 *out_char_ptr; /* 0x0C */
};

extern s32 sceDeci2ExRecv(s32 socket, void *buf, u32 len);
extern s32 sceDeci2ExSend(s32 s, void *buf, u16 len);
extern void QueuePeekWriteDone(void *dev);
extern void kprintf(u32 msg, ...);

/*
 * sceTtyHandler: Handles tty event codes (reads, writes, flush, etc.)
 * param_1: event code
 * param_2: event length / arg
 * param_3: pointer to TtyChannel struct
 */
void sceTtyHandler(s32 code, s32 len, struct TtyChannel *tty) {
    if (code == 3) {
        s32 written = sceDeci2ExSend(tty->socket, tty->write_buf, (u16)tty->write_len);
        if (written >= 0) {
            tty->write_buf = (u8 *)tty->write_buf + written;
            tty->write_len -= written;
            return;
        }
        kprintf(0x1e63b8);
        tty->unk_0c = 0;
        return;
    }

    if (code < 4) {
        if (code <= 0) {
            return;
        }

        if (len == 0) {
            u16 *pkt = (u16 *)tty->read_buf;
            s32 i = 12;
            while (i < *pkt) {
                u8 b = tty->read_buf[i];
                i++;
                *(*(u8 **)((u8 *)tty->dev + 0xc)) = b;
                QueuePeekWriteDone(tty->dev);
            }
            tty->read_len = 0;
            return;
        }

        if ((u32)(tty->read_len + len) >= 0x141) {
            kprintf(0x1e6378);
        }

        s32 read_bytes = sceDeci2ExRecv(tty->socket, tty->read_buf + tty->read_len, (u16)len);
        if (read_bytes < 0) {
            kprintf(0x1e63a0);
        }
        tty->read_len += read_bytes;
        return;
    }

    if (code == 4) {
        if (tty->write_len != 0) {
            kprintf(0x1e63d0, tty->write_len);
        }
        tty->unk_0c = 0;
    }
}
