#include "ps2types.h"

extern u8 *D_001F1EBC; /* 'Trck' chunk */

/*
 * Scans the track's 0x40-byte sector records (at trck+0x14, count at trck+0x10)
 * and returns the index of the sector whose center (+0x20) is closest to `pos`.
 */
s32 track_find_nearest_sector(const f32 *pos)
{
    /* The original never initialises its best index ($a2): with no point closer than 2^31 (or an empty list) it
       returns count - <caller's $a2>. Start from the incoming $a2 to keep that contract. */
    register s32 a2_in __asm__("$6");
    __asm__ volatile("" : "=r"(a2_in));

    u8 *trck = D_001F1EBC;
    u8 *cur = *(u8 **)(trck + 0x14);
    s32 rem = (s32)trck[0x10];
    f32 best_d = 1073741824.0f; /* 0x4e800000 */
    s32 best_rem = a2_in;

    while (rem > 0) {
        const f32 *center = (const f32 *)(cur + 0x20);
        f32 dx = center[0] - pos[0];
        f32 dy = center[1] - pos[1];
        f32 dz = center[2] - pos[2];
        f32 d = (dz * dz) + (dx * dx + dy * dy);
        if (d < best_d) {
            best_d = d;
            best_rem = rem;
        }
        rem--;
        cur += 0x40;
    }
    return (s32)trck[0x10] - best_rem;
}
