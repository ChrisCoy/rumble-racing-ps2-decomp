/* @orig func_0010D338 0x0010D338 */
#include "ps2types.h"

struct FsReadBuffer {
    s32 len0;       /* 0x00 */
    s32 len1;       /* 0x04 */
    u8 *dst0;       /* 0x08 */
    u8 *dst1;       /* 0x0C */
    u8 src0[0x40];  /* 0x10 */
    u8 src1[0x40];  /* 0x50 */
};

/*
 * fs_read_intr
 *
 * Copies buffered head/tail misaligned fragments to destination buffers.
 * Uncached pointer is formed via (*arg0 | 0x20000000).
 * Note: `0010D348: blezl $v0, 0x10d38c` is branch-likely, so its delay slot
 * `lw $v0, 4($a2)` (loading len1) executes ONLY when len0 <= 0 (branch taken)
 * and is nullified when len0 > 0. Thus the two copies are completely independent:
 * len0 > 0 copies src0 -> dst0, and len1 > 0 copies src1 -> dst1.
 */
void fs_read_intr(u32 *arg0) {
    struct FsReadBuffer *buf = (struct FsReadBuffer *)(*arg0 | 0x20000000);
    s32 i;

    if (buf->len0 > 0) {
        for (i = 0; i < buf->len0; i++) {
            buf->dst0[i] = buf->src0[i];
        }
    }

    if (buf->len1 > 0) {
        for (i = 0; i < buf->len1; i++) {
            buf->dst1[i] = buf->src1[i];
        }
    }
}
