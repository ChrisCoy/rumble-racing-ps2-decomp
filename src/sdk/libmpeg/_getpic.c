/* @orig func_00107870 0x00107870 */
#include "ps2types.h"

/*
 * func_00107870 (_getpic)
 *
 * Checks state flags, processes events from func_001056E8 until DAT_001dbe80 is set,
 * and executes a switch table for values 0..4 (sub-picture/frame processing).
 */

extern s32 _nextHeader(void); /* func_001056E8 */
extern s32 _decodeOrSkip(void *, s32, u32); /* func_00107B08 */
extern s32 _sceMpegFlush(void *); /* func_00107CB8 */
extern void _Error1(const char *fmt, u32 arg); /* func_00107EF0 */

extern s32 D_001DB7AC;
extern s32 D_001DBE80;

s32 _getpic(void *arg0) {
    u32 *s0;
    s32 event;
    s32 res;

    s0 = *(u32 **)((u8 *)arg0 + 0x40);

    s0[0] = 0;
    if ((s0[0x36] & 0x3F) != 0) {
        _Error1((const char *)0x001E61A8, s0[0x36]);
        return -1;
    }

    D_001DBE80 = 0;
    event = 1;
    res = 0;

    do {
        if (res == -1) {
            if ((u32)event >= 5) {
                continue;
            }
        } else {
            do {
                event = _nextHeader();
                if (event == 0) {
                    break;
                }
            } while (D_001DB7AC != s0[0x35]);

            if ((u32)event >= 5) {
                continue;
            }
        }

        switch (event) {
            case 0:
                _sceMpegFlush(arg0);
                s0[0] = 1;
                break;

            case 1:
                s0[0x2A] = 0;
                s0[0x29] = 0;
                s0[0x28] = 0;
                res = _decodeOrSkip(arg0, 0, s0[0x25]);
                s0[0x28]++;
                break;

            case 2:
                res = _decodeOrSkip(arg0, s0[0x29], s0[0x26]);
                s0[0x29]++;
                break;

            case 3:
            case 4:
                res = _decodeOrSkip(arg0, s0[0x2A], s0[0x27]);
                s0[0x2A]++;
                break;

            default:
                break;
        }
    } while (D_001DBE80 == 0);

    return 1;
}
