/* @orig func_00112B08 0x00112B08 */
#include "ps2types.h"

struct MceFixAlign {
    s32 size0;        /* 0x00 */
    s32 size1;        /* 0x04 */
    u8 *dst0;         /* 0x08 */
    u8 *dst1;         /* 0x0c */
    u8 buf0[0x40];    /* 0x10 */
    u8 buf1[0x40];    /* 0x50 */
};

/*
 * mceIntrReadFixAlign:
 * Copies unaligned buffer chunks from uncached scratch/DMA buffers
 * to destination pointers (buf0 to dst0, buf1 to dst1).
 */
void mceIntrReadFixAlign(struct MceFixAlign *p) {
    s32 i;
    u8 *src;
    u8 *dst;

    p = (struct MceFixAlign *)((u32)p | 0x20000000);

    if (p->size0 != 0) {
        dst = p->dst0;
        if (p->size0 > 0) {
            i = 0;
            src = p->buf0;
            do {
                *dst++ = src[i++];
            } while (i < p->size0);
        }
    }

    if (p->size1 != 0) {
        dst = p->dst1;
        if (p->size1 > 0) {
            i = 0;
            src = p->buf1;
            do {
                *dst++ = src[i++];
            } while (i < p->size1);
        }
    }
}
