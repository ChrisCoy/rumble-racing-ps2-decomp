/* @orig func_00117E28 0x00117E28 */
#include "ps2types.h"

/*
 * Rumble Racing (SLUS_201.74)
 * func_00117E28 (_free_r)
 *
 * Implementation of free() in standard C library (dlmalloc variant / newlib).
 * Frees a memory chunk, coalesces adjacent free chunks, and reinserts into bins.
 */

struct malloc_chunk {
    u32 prev_size;
    u32 size;
    struct malloc_chunk *fd;
    struct malloc_chunk *bk;
};

extern void __malloc_lock(void);
extern void __malloc_unlock(void);
extern void _malloc_trim_r(void *reent, u32 arg1);

/* Bins and state array located around 0x001dc368 */
extern u8 D_001DC368[];
#define MALLOC_STATE ((struct malloc_chunk *)D_001DC368)
#define BIN_HEAD(i)  ((struct malloc_chunk *)&D_001DC368[(i) * 8])

extern u64 D_001DC770;
extern u32 D_001DC778;

/* newlib unlink in the original's order: load fd and bk first, then fd->bk = bk, bk->fd = fd */
#define UNLINK(c) do { struct malloc_chunk *fd_ = (c)->fd, *bk_ = (c)->bk; fd_->bk = bk_; bk_->fd = fd_; } while (0)

void _free_r(void *reent, void *mem) {
    struct malloc_chunk *p;
    struct malloc_chunk *next;
    u32 hd;
    u32 sz;
    u32 nextsz;
    u32 prevsz;
    s32 is_last;
    u32 bindex;

    if (mem == NULL) {
        return;
    }

    __malloc_lock();

    p = (struct malloc_chunk *)((u8 *)mem - 8);
    hd = p->size;
    sz = hd & ~1U;
    next = (struct malloc_chunk *)((u8 *)p + sz);
    nextsz = next->size & ~3U;

    if (next == MALLOC_STATE->fd) {
        /* Merge with top chunk */
        sz += nextsz;
        if ((hd & 1U) == 0) {
            prevsz = *(u32 *)((u8 *)mem - 8);
            p = (struct malloc_chunk *)((u8 *)p - prevsz);
            sz += prevsz;
            UNLINK(p);
        }
        MALLOC_STATE->fd = p;
        p->size = sz | 1;
        if ((u64)sz >= D_001DC770) {
            _malloc_trim_r(reent, D_001DC778);
        }
        __malloc_unlock();
        return;
    }

    next->size = nextsz;
    is_last = 0;

    if ((hd & 1U) == 0) {
        prevsz = *(u32 *)((u8 *)mem - 8);
        p = (struct malloc_chunk *)((u8 *)p - prevsz);
        sz += prevsz;   /* unconditional (00117F1C, bne delay slot) = newlib's sz += prevsz */
        if (p->fd == &MALLOC_STATE->fd) {
            is_last = 1;
        } else {
            UNLINK(p);
        }
    }

    if ((*(u32 *)((u8 *)next + nextsz + 4) & 1) == 0) {
        sz += nextsz;
        if (is_last) {
            UNLINK(next);
        } else if (next->fd == &MALLOC_STATE->fd) {
            struct malloc_chunk *lr = next->fd;
            lr->bk = p;
            is_last = 1;
            lr->fd = p;
            p->fd = lr;
            p->bk = lr;
            goto skip_unlink;
        } else {
            UNLINK(next);
        }
    }

skip_unlink:
    p->size = sz | 1;
    *(u32 *)((u8 *)p + sz) = sz;

    if (!is_last) {
        if (sz < 0x200) {
            bindex = sz >> 3;
            struct malloc_chunk *b = BIN_HEAD(bindex);
            struct malloc_chunk *f = b->fd;
            u32 blocks = *(volatile u32 *)&D_001DC368[4];   /* read before, written after the links (orig order) */

            p->bk = b;
            p->fd = f;
            b->fd = p;
            f->bk = p;
            *(volatile u32 *)&D_001DC368[4] = blocks | (1U << ((s32)bindex >> 2));
        } else {
            u32 v = sz >> 9;
            if (v == 0) {
                bindex = sz >> 3;
            } else if (v < 5) {
                bindex = (sz >> 6) + 0x38;
            } else if (v < 0x15) {
                bindex = v + 0x5b;
            } else if (v < 0x55) {
                bindex = (sz >> 12) + 0x6e;
            } else if (v < 0x155) {
                bindex = (sz >> 15) + 0x77;
            } else if (v < 0x555) {
                bindex = (sz >> 18) + 0x7c;
            } else {
                bindex = 0x7e;
            }

            struct malloc_chunk *b = BIN_HEAD(bindex);
            struct malloc_chunk *f = b->fd;

            if (f == b) {
                *(u32 *)&D_001DC368[4] |= (1U << ((s32)bindex >> 2));
            } else {
                /* newlib frontlink: while (F != B && S < chunksize(F)) F = F->fd; B = F->bk; */
                while (f != b && sz < (f->size & ~3)) {
                    f = f->fd;
                }
                b = f->bk;
            }

            p->bk = b;
            p->fd = f;
            b->fd = p;
            f->bk = p;
        }
    }

    __malloc_unlock();
}
