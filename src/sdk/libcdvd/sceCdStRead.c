/* @orig func_00112270 0x00112270 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern s32 sceSifWriteBackDCache(void *buf, u32 size); /* func_0010BCB0 */
extern u32 sceCdStream(u32 mode, u32 sectors, void *buf, u32 arg3, void *arg4); /* func_001124D0 */
extern s32 printf(const char *fmt, ...); /* func_0011A8C8 */

/*
 * Global variables
 */
extern s32 D_001DBFE8;
extern s32 D_001DC030;
extern u8 D_001DC040[];
extern char D_001E69F0[];
extern char D_001E6A20[];
extern char D_001E6A68[];

/*
 * sceCdStRead
 *
 * Reads streaming data from optical disc into a buffer.
 * Parameters:
 *   sectors: number of sectors to read
 *   buf: destination buffer pointer
 *   mode: read mode (0 = single blocking/direct read, non-zero = loop until done or stall)
 *   err: pointer to store the resulting error code
 */
u32 sceCdStRead(u32 sectors, void *buf, u32 mode, u32 *err) {
    u32 total_read;
    u32 last_err;

    if (D_001DBFE8 > 0) {
        printf(D_001E69F0, sectors, mode);   /* "size= %d mode= %d": $a2 = mode untouched */
    }

    if (D_001DC030 == 0) {
        return 0;
    }

    total_read = 0;
    sceSifWriteBackDCache(buf, sectors << 11);

    if (mode == 0) {
        u32 res = sceCdStream(0, sectors, buf, 2, D_001DC040);
        *err = res >> 16;
        return res & 0xFFFF;
    }

    last_err = 0;
    while (1) {
        u32 read_count;
        u32 status;
        u32 res = sceCdStream(0, sectors - total_read, (u8 *)buf + (total_read << 11), 2, D_001DC040);

        read_count = res & 0xFFFF;
        status = res >> 16;
        total_read += read_count;

        if (status != 0) {
            last_err = status;
            if (D_001DBFE8 > 0) {
                printf(D_001E6A20, total_read, read_count, sectors, status);
            }
        }

        if (total_read == sectors) {
            break;
        }

        if (status != 0 && read_count == 0) {
            break;
        }
    }

    if (D_001DBFE8 > 0) {
        printf(D_001E6A68);
    }

    *err = last_err;
    return total_read;
}
