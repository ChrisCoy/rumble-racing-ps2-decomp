/* @orig func_0010AA30 0x0010AA30 */
#include "ps2types.h"

/*
 * Reads characters from TTY device buffer into a destination buffer until
 * either a newline ('\n' / 0x0A) or carriage return ('\r' / 0x0D) is encountered,
 * or until the specified maximum length is reached.
 */

struct TtyDevice {
    u8 pad[4];
    volatile s32 ready;
    u8 *read_ptr;
};

extern struct TtyDevice *D_001F7128;
extern void QueuePeekReadDone(struct TtyDevice *tty);

s32 sceTtyRead(char *buf, s32 max_len) {
    s32 count = 0;

    if (max_len > 0) {
        do {
            s32 next_count = count + 1;

            while (D_001F7128->ready == 0) {
                /* busy wait for incoming character */
            }

            buf[count] = *D_001F7128->read_ptr;
            QueuePeekReadDone(D_001F7128);

            if (buf[count] == '\n' || buf[count] == '\r') {
                return next_count;
            }

            count = next_count;
        } while (count < max_len);
    }

    return count;
}
