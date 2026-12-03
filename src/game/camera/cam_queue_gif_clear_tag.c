/* @orig func_00156830 0x00156830 */
#include "ps2types.h"

/* func_00156830: R5900 callers pass arg0 as ONE 128-bit $a0 and mode in $a1; queues a GIF tag pair (or the
 * 128-bit value itself) into the packet at D_00000490 and the per-mode trailer qwords. */

typedef struct {
    u32 w[4];
} QWord;

extern s32 D_000003b4;
extern u8 D_000003b8;
extern QWord *D_00000490;

extern QWord D_000003c0;
extern QWord D_000003d0;
extern QWord D_00000400;
extern QWord D_00000410;
extern QWord D_00000420;
extern QWord D_00000430;
extern QWord D_00000440;

static inline __attribute__((always_inline)) void body(u64 lo, u64 hi, u8 mode)
{
    s32 index = D_000003b4 >> 2;
    QWord *dest = D_00000490;

    if ((lo | hi) == 0) {
        dest[index++] = D_00000430;
        D_000003b8 = 0;
    } else {
        u64 *q;
        dest[index++] = D_00000440;
        q = (u64 *)&dest[index++];
        q[0] = lo;
        q[1] = hi;
        D_000003b8 = 1;
    }

    switch (mode) {
    case 0:
    case 1:
    default:
        dest[index++] = D_00000420;
        dest[index++] = D_000003d0;
        break;
    case 2:
        dest[index++] = D_00000410;
        dest[index++] = D_000003c0;
        break;
    case 3:
        dest[index++] = D_00000400;
        dest[index++] = D_000003c0;
        break;
    }

    D_000003b4 = index << 2;
}

/* The callers pass the 128-bit value in $a0 itself (GCC would pass a u128 by reference) and the mode in $a1: take
   both registers as they are on entry and split $a0 with pcpyud (the only inline asm). */
void cam_queue_gif_clear_tag(void)
{
    register u64 a0 __asm__("$4");
    register u64 a1 __asm__("$5");
    u64 hi;

    __asm__ volatile("" : "=r"(a0), "=r"(a1));
    __asm__("pcpyud %0,%1,%1" : "=r"(hi) : "r"(a0));
    body(a0, hi, (u8)a1);
}
