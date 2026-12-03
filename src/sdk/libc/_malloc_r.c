/* @orig func_00118CB8 0x00118CB8 */
#include "ps2types.h"

/*
 * Implementation of _malloc_r (Doug Lea malloc / dlmalloc 2.x variant).
 * Allocates requested bytes with alignment, search in small bins, tree/large bins,
 * remainder splitting, and top chunk allocation.
 */

struct malloc_chunk {
    u32 prev_size;
    u32 size;
    struct malloc_chunk *fd;
    struct malloc_chunk *bk;
};

extern void __malloc_lock(void); /* func_00119858 */
extern void __malloc_unlock(void); /* func_00119860 */
extern void malloc_extend_top(void *reent, u32 bytes); /* func_00118A60 */

extern u8 D_001DC368[];

#define MALLOC_STATE ((struct malloc_chunk *)D_001DC368)
#define BIN_AT(i)    ((struct malloc_chunk *)((u8 *)MALLOC_STATE + (i) * 8))
#define BINBLOCKS    (*(u32 *)((u8 *)MALLOC_STATE + 4))
#define LAST_REMAINDER (*(struct malloc_chunk **)((u8 *)MALLOC_STATE + 0x10))
#define TOP_CHUNK    (*(struct malloc_chunk **)((u8 *)MALLOC_STATE + 8))

void *_malloc_r(void *reent, u32 bytes) {
    u32 nb;
    u32 idx;
    struct malloc_chunk *victim;
    struct malloc_chunk *remainder;
    s64 remainder_size;

    if (bytes + 0x13 < 0x1F) {
        nb = 0x10;
    } else {
        nb = (bytes + 0x13) & ~0xFU;
    }

    __malloc_lock();

    if (nb < 0x1F8) {
        struct malloc_chunk *bin = (struct malloc_chunk *)((u8 *)MALLOC_STATE + nb);
        victim = bin->bk;
        if (victim != bin) {
            u32 csize = victim->size & ~3U;
            struct malloc_chunk *next = (struct malloc_chunk *)((u8 *)victim + csize);
            struct malloc_chunk *bck = victim->bk;
            struct malloc_chunk *fwd = victim->fd;
            bck->fd = fwd;
            fwd->bk = bck;
            next->size |= 1;
            __malloc_unlock();
            return (void *)((u8 *)victim + 8);
        }
        idx = (nb >> 3) + 2;
    } else {
        u32 x = nb >> 9;
        if (x == 0) {
            idx = nb >> 3;
        } else if (x < 5) {
            idx = (nb >> 6) + 0x38;
        } else if (x < 0x15) {
            idx = x + 0x5B;
        } else if (x < 0x55) {
            idx = (nb >> 12) + 0x6E;
        } else if (x < 0x155) {
            idx = (nb >> 15) + 0x77;
        } else if (x < 0x555) {
            idx = (nb >> 18) + 0x7C;
        } else {
            idx = 0x7E;
        }

        victim = BIN_AT(idx)->bk;
        while (victim != BIN_AT(idx)) {
            u32 csize = victim->size & ~3U;
            if (csize < nb) {
                remainder_size = -(s64)(u32)(nb - csize);
            } else {
                remainder_size = (s64)(u32)(csize - nb);
            }

            if (remainder_size >= 0x10) {
                break;
            }
            if (remainder_size >= 0) {
                struct malloc_chunk *next = (struct malloc_chunk *)((u8 *)victim + csize);
                struct malloc_chunk *bck = victim->bk;
                struct malloc_chunk *fwd = victim->fd;
                bck->fd = fwd;
                fwd->bk = bck;
                next->size |= 1;
                __malloc_unlock();
                return (void *)((u8 *)victim + 8);
            }
            victim = victim->bk;
        }
        idx++;
    }

    if (LAST_REMAINDER != BIN_AT(1)) {
        victim = LAST_REMAINDER;
        u32 csize = victim->size & ~3U;
        if (csize < nb) {
            remainder_size = -(s64)(u32)(nb - csize);
        } else {
            remainder_size = (s64)(u32)(csize - nb);
        }

        if (remainder_size >= 0x10) {
            remainder = (struct malloc_chunk *)((u8 *)victim + nb);
            victim->size = nb | 1;
            LAST_REMAINDER = remainder;
            remainder->size = (u32)remainder_size | 1;
            *(u32 *)((u8 *)remainder + (u32)remainder_size) = (u32)remainder_size;
            remainder->fd = BIN_AT(1);
            remainder->bk = BIN_AT(1);
            BIN_AT(1)->bk = remainder;
            BIN_AT(1)->fd = remainder;
            __malloc_unlock();
            return (void *)((u8 *)victim + 8);
        }

        BIN_AT(1)->bk = BIN_AT(1);
        BIN_AT(1)->fd = BIN_AT(1);

        if (remainder_size >= 0) {
            struct malloc_chunk *next = (struct malloc_chunk *)((u8 *)victim + csize);
            next->size |= 1;
            __malloc_unlock();
            return (void *)((u8 *)victim + 8);
        }

        if (csize < 0x200) {
            u32 bidx = csize >> 3;
            struct malloc_chunk *head = BIN_AT(bidx);
            struct malloc_chunk *fwd = head->fd;
            victim->bk = head;
            victim->fd = fwd;
            BINBLOCKS |= (1U << (bidx >> 2));
            head->fd = victim;
            fwd->bk = victim;
        } else {
            u32 bidx;
            u32 x = csize >> 9;
            if (x == 0) {
                bidx = csize >> 3;
            } else if (x < 5) {
                bidx = (csize >> 6) + 0x38;
            } else if (x < 0x15) {
                bidx = x + 0x5B;
            } else if (x < 0x55) {
                bidx = (csize >> 12) + 0x6E;
            } else if (x < 0x155) {
                bidx = (csize >> 15) + 0x77;
            } else if (x < 0x555) {
                bidx = (csize >> 18) + 0x7C;
            } else {
                bidx = 0x7E;
            }

            struct malloc_chunk *head = BIN_AT(bidx);
            struct malloc_chunk *fwd = head->fd;
            if (fwd == head) {
                BINBLOCKS |= (1U << (bidx >> 2));
            } else if (csize < (fwd->size & ~3U)) {
                while (fwd != head && (fwd->size & ~3U) > csize) {
                    fwd = fwd->fd;
                }
                head = fwd->bk;
            } else {
                head = fwd->bk;
            }
            victim->bk = head;
            victim->fd = fwd;
            head->fd = victim;
            fwd->bk = victim;
        }
    }

    u64 block_bit = 1ULL << (idx >> 2);
    if (block_bit <= (u64)BINBLOCKS) {
        if ((block_bit & (u64)BINBLOCKS) == 0) {
            idx &= ~3U;
            do {
                block_bit <<= 1;
                idx += 4;
            } while ((block_bit & (u64)BINBLOCKS) == 0);
        }

        while (1) {
            u32 start_idx = idx;
            struct malloc_chunk *start_head = BIN_AT(idx);
            struct malloc_chunk *head = start_head;
            victim = head->bk;
            while (1) {
                if (victim != head) {
                    u32 csize = victim->size;
                    while (1) {
                        csize &= ~3U;
                        if (csize < nb) {
                            remainder_size = -(s64)(u32)(nb - csize);
                        } else {
                            remainder_size = (s64)(u32)(csize - nb);
                        }

                        if (remainder_size >= 0x10) {
                            struct malloc_chunk *bck = victim->bk;
                            struct malloc_chunk *fwd = victim->fd;
                            bck->fd = fwd;
                            fwd->bk = bck;
                            remainder = (struct malloc_chunk *)((u8 *)victim + nb);
                            victim->size = nb | 1;
                            LAST_REMAINDER = remainder;
                            remainder->size = (u32)remainder_size | 1;
                            *(u32 *)((u8 *)remainder + (u32)remainder_size) = (u32)remainder_size;
                            remainder->fd = BIN_AT(1);
                            remainder->bk = BIN_AT(1);
                            BIN_AT(1)->bk = remainder;
                            BIN_AT(1)->fd = remainder;
                            __malloc_unlock();
                            return (void *)((u8 *)victim + 8);
                        }

                        if (remainder_size >= 0) {
                            struct malloc_chunk *bck = victim->bk;
                            struct malloc_chunk *fwd = victim->fd;
                            struct malloc_chunk *next = (struct malloc_chunk *)((u8 *)victim + csize);
                            next->size |= 1;
                            bck->fd = fwd;
                            fwd->bk = bck;
                            __malloc_unlock();
                            return (void *)((u8 *)victim + 8);
                        }

                        victim = victim->bk;
                        if (victim == head) {
                            break;
                        }
                        csize = victim->size;
                    }
                }

                head = (struct malloc_chunk *)((u8 *)head + 8);
                if ((s32)idx < 0x3F) {
                    head = (struct malloc_chunk *)((u8 *)head + 8);
                    idx++;
                }
                idx++;
                if ((idx & 3) == 0) {
                    break;
                }
                victim = head->bk;
            }

            {
                u64 next_bit = block_bit << 1;
                struct malloc_chunk *bscan = start_head;
                u32 bidx = start_idx;
                for (;;) {
                    if ((bidx & 3) == 0) {
                        BINBLOCKS &= ~(u32)block_bit;
                        break;
                    }
                    bscan = (struct malloc_chunk *)((u8 *)bscan - 8);
                    bidx--;
                    if (bscan->fd != bscan) {
                        break;
                    }
                }
                block_bit = next_bit;
            }

            if ((u64)BINBLOCKS < block_bit || block_bit == 0) {
                break;
            }

            if ((block_bit & (u64)BINBLOCKS) == 0) {
                do {
                    block_bit <<= 1;
                    idx += 4;
                } while ((block_bit & (u64)BINBLOCKS) == 0);
            }
        }
    }

    victim = TOP_CHUNK;
    u32 top_size = victim->size & ~3U;
    if (top_size < nb) {
        remainder_size = -(s64)(u32)(nb - top_size);
    } else {
        remainder_size = (s64)(u32)(top_size - nb);
    }

    if (top_size < nb || remainder_size < 0x10) {
        malloc_extend_top(reent, nb);
        victim = TOP_CHUNK;
        top_size = victim->size & ~3U;
        if (top_size < nb) {
            remainder_size = -(s64)(u32)(nb - top_size);
        } else {
            remainder_size = (s64)(u32)(top_size - nb);
        }
        if (top_size < nb || remainder_size < 0x10) {
            __malloc_unlock();
            return (void *)0;
        }
    }

    victim->size = nb | 1;
    remainder = (struct malloc_chunk *)((u8 *)victim + nb);
    remainder->size = (u32)remainder_size | 1;
    TOP_CHUNK = remainder;

    __malloc_unlock();
    return (void *)((u8 *)victim + 8);
}
