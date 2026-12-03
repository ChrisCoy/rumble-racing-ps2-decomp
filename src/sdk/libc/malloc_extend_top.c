/* @orig func_00118A60 0x00118A60 */
#include "ps2types.h"

extern u8 D_001DC368[];
extern u64 D_001DC778;
extern u8 *D_001DC780;
extern u64 D_001DC788;
extern u64 D_001DC790;
extern u32 D_001DC798;

extern void _free_r(void *av, void *mem);
extern void *_sbrk_r(void *av, s32 size);

/*
 * func_00118A60 (malloc_extend_top)
 * Extends the top chunk by requesting more memory via func_0011A978 (MORECORE).
 * Handles heap alignment, page rounding, non-contiguous sbrk regions,
 * and turning leftover previous top space into a freed chunk.
 */
void malloc_extend_top(void *av, u32 nb) {
    u8 *top = *(u8 **)&D_001DC368[8];
    u32 top_size = *(u32 *)(top + 4) & ~3;
    u8 *old_end = top + top_size;
    s32 size = (s32)((u64)nb + D_001DC778 + 0x10);
    u8 *brk;

    if (D_001DC780 != (u8 *)-1) {
        size = (size + 0xFFF) & -0x1000;
    }

    brk = (u8 *)_sbrk_r(av, size);
    if (brk == (u8 *)-1) {
        return;
    }

    if (brk < old_end && top != D_001DC368) {
        return;
    }

    D_001DC798 += size;

    if (brk == old_end) {
        *(u32 *)(*(u8 **)&D_001DC368[8] + 4) = (size + top_size) | 1;
    } else {
        s32 front_misalign;
        s32 correction;
        u8 *p2;

        if (D_001DC780 == (u8 *)-1) {
            D_001DC780 = brk;
        } else {
            D_001DC798 += (u32)(brk - old_end);
        }

        front_misalign = (u32)(brk + 8) & 0xF;
        if (front_misalign != 0) {
            correction = 0x10 - front_misalign;
            brk += correction;
        } else {
            correction = 0;
        }

        correction += 0x1000 - ((u32)(brk + size) & 0xFFF);

        p2 = (u8 *)_sbrk_r(av, correction);
        if (p2 == (u8 *)-1) {
            return;
        }

        D_001DC798 += correction;
        *(u32 *)(brk + 4) = ((u32)(p2 - brk) + correction) | 1;
        *(u8 **)&D_001DC368[8] = brk;

        if (top != D_001DC368) {
            if (top_size < 0x10) {
                *(u32 *)(brk + 4) = 1;
                return;
            }

            top_size = (top_size - 12) & ~0xF;
            *(u32 *)(top + 4) = (*(u32 *)(top + 4) & 1) | top_size;
            *(u32 *)(top + top_size + 8) = 5;
            *(u32 *)(top + top_size + 4) = 5;

            if (top_size >= 0x10) {
                _free_r(av, top + 8);
            }
        }
    }

    if (D_001DC788 < (u64)D_001DC798) {
        D_001DC788 = D_001DC798;
    }
    if (D_001DC790 < (u64)D_001DC798) {
        D_001DC790 = D_001DC798;
    }
}
