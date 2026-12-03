/* @orig func_00107D38 0x00107D38 */
#include "ps2types.h"

/* Forward declarations */
void _lastFrame(s32 arg0);

extern void _Error(const char *msg); /* func_00107F20 */
extern void _dispRefImage(void *arg0); /* func_001069E8 */
extern void _dispRefImageField(void *arg0, void *arg1); /* func_00106B00 */

extern s32 D_001DB71C;
extern u8 D_001E6208[];
extern s32 D_001DB7AC;
extern void *D_001DB604;
extern void *D_001DB610;
extern void *D_001DB61C;

/**
 * _lastFrame
 *
 * Checks frame/state flag D_001DB71C; if set, delegates to func_00107F20 with buffer
 * D_001E6208 and arg0. Otherwise, checks mode flag D_001DB7AC and dispatches to either
 * func_001069E8 or func_00106B00 with decremented arg1 (arg1 - 1). Finally, resets
 * D_001DB71C to 0.
 */
void _lastFrame(s32 arg0)
{
    (void)arg0; /* orig forwards arg0 (in $a1, -1 for the display paths) to callees that ignore it */
    if (D_001DB71C != 0) {
        _Error((const char *)D_001E6208); /* arg0 also left in $a1; callee ignores it */
    } else if (D_001DB7AC == 3) {
        _dispRefImage(D_001DB604);
    } else {
        _dispRefImageField(D_001DB610, D_001DB61C);
    }
    D_001DB71C = 0;
}
