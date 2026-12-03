/* @orig func_00118148 0x00118148 */
#include "ps2types.h"

/* Forward declaration */
s32 _malloc_trim_r(void *reent, u32 pad);

/* Known callees */
extern void __malloc_lock(void); /* func_00119858 */
extern void __malloc_unlock(void); /* func_00119860 */

/* Unknown callees */
extern s32 _sbrk_r(void *reent, s32 incr); /* func_0011A978 */
extern s32 __muldi3(s32 val, s32 align); /* func_0011DDA0 */
extern s32 __udivdi3(s32 val, s32 align); /* func_0011DE00 */

/* Global data / addresses:
 * 0x1e - 0x3c98 = 0x001dc368 -> D_001DC368 (has member at offset 8 -> 0x001DC370: top chunk ptr)
 * 0x1e - 0x3880 = 0x001DC780 -> D_001DC780 (sbrk base)
 * 0x1e - 0x3868 = 0x001DC798 -> D_001DC798 (sbrked_mem)
 */
extern u8 *D_001DC370;
extern s32 D_001DC780;
extern s32 D_001DC798;

/**
 * _malloc_trim_r (0x00118148)
 * Releases unused memory at the top of the heap back to the system via sbrk.
 */
s32 _malloc_trim_r(void *reent, u32 pad)
{
    s32 top_size;
    s32 extra;
    s32 current_brk;

    __malloc_lock();

    top_size = *(u32 *)(D_001DC370 + 4) & ~3;
    extra = __udivdi3(top_size - pad + 0xfef, 0x1000);
    extra = __muldi3(extra - 1, 0x1000);

    if (extra >= 0x1000) {
        current_brk = _sbrk_r(reent, 0);
        if (current_brk == (s32)(D_001DC370 + top_size)) {
            if (_sbrk_r(reent, -extra) != -1) {
                *(u32 *)(D_001DC370 + 4) = (top_size - extra) | 1;
                D_001DC798 -= extra;
                __malloc_unlock();
                return 1;
            }

            current_brk = _sbrk_r(reent, 0);
            top_size = current_brk - (s32)D_001DC370;
            if (top_size >= 0x10) {
                D_001DC798 = current_brk - D_001DC780;
                *(u32 *)(D_001DC370 + 4) = top_size | 1;
            }
        }
    }

    __malloc_unlock();
    return 0;
}
