/* @orig func_001C4830 0x001C4830 */
#include "ps2types.h"

extern s32 sceMcOpen(s32 a0, s32 a1, void *a2, u32 a3); /* func_001128C8 */
extern s32 sceMcMkdir(s32 a0, s32 a1, void *a2); /* func_001129B0 */
extern s32 sceMcClose(u32 a0); /* func_001129E8 */
extern s32 sceMcSeek(u32 a0, u32 a1, u32 a2); /* func_00112A78 */
extern s32 sceMcRead(u32 a0, u32 a1, u32 a2); /* func_00112B98 */
extern s32 sceMcWrite(u32 a0, u32 a1, u32 a2); /* func_00112C70 */
extern s32 sceMcGetDir(s32 a0, s32 a1, void *a2, u32 a3, u32 a4, u32 a5); /* func_00113028 */
extern s32 sceMcChdir(s32 a0, s32 a1, void *a2, u32 a3); /* func_00113198 */
extern s32 sceMcFormat(s32 a0, s32 a1); /* func_00113280 */
extern s32 sceMcDelete(s32 a0, s32 a1, void *a2); /* func_00113310 */
extern s32 sceMcFlush(u32 a0); /* func_001133E8 */
extern s32 sceMcSetFileInfo(s32 a0, s32 a1, void *a2, u32 a3, u32 a4); /* func_00113478 */
extern s32 sceMcRename(s32 a0, s32 a1, void *a2, void *a3); /* func_001135D0 */
extern s32 sceMcUnformat(s32 a0, s32 a1); /* func_001136D0 */
extern s32 sceMcGetEntSpace(s32 a0, s32 a1, void *a2); /* func_00113760 */

extern s32 D_00245410;
extern s32 D_00245414;
extern s32 D_00245418;
extern u8 D_0024542C;
extern u8 D_00245434;
extern u8 D_00245435;
extern u8 D_00245438;
extern s32 D_0024543C;
extern s32 D_00245440;
extern u32 D_00245444;
extern u32 D_00245448;
extern u32 D_0024544C;
extern u8 D_00245454[];
extern u8 D_00245854[];
extern u32 D_00245C54;
extern u32 D_00245C58;
extern u32 D_00245C5C;
extern u32 D_00245C64;
extern u32 D_00245C68;
extern u32 D_00245C6C;
extern u32 D_00245C78;
extern u8 D_00245C88[];
extern u8 D_00245C98[];

/* Dispatches memory card / file operation commands based on pending command ID. */
void memcard_dispatch_cmd(void) {
    s32 res;

    if (D_00245434 != 1 || D_00245410 != 0) {
        return;
    }

    switch (D_00245438) {
    case 15:
        res = sceMcUnformat(D_0024543C, D_00245440);
        break;
    case 14:
        *(u32 *)(D_00245C98 + D_0024543C * 0x14 + D_00245440 * 0x14) = 0;
        res = sceMcFormat(D_0024543C, D_00245440);
        break;
    case 11:
        res = sceMcGetDir(D_0024543C, D_00245440, D_00245454, 0, D_00245C54, D_00245C58);
        break;
    case 12:
        res = sceMcSetFileInfo(D_0024543C, D_00245440, D_00245454, D_00245C58, D_00245C64);
        break;
    case 2:
        res = sceMcOpen(D_0024543C, D_00245440, D_00245454, D_00245C5C);
        break;
    case 3:
        res = sceMcClose(D_00245444);
        break;
    case 4:
        res = sceMcSeek(D_00245444, D_00245C68, D_00245C6C);
        break;
    case 5:
        res = sceMcRead(D_00245444, D_00245448, D_0024544C);
        break;
    case 6:
        res = sceMcWrite(D_00245444, D_00245448, D_0024544C);
        break;
    case 13:
        res = sceMcDelete(D_0024543C, D_00245440, D_00245454);
        break;
    case 7:
        res = sceMcFlush(D_00245444);
        break;
    case 8:
        res = sceMcMkdir(D_0024543C, D_00245440, D_00245454);
        break;
    case 9:
        res = sceMcChdir(D_0024543C, D_00245440, D_00245454, D_00245C78);
        break;
    case 10:
        res = sceMcGetDir(D_0024543C, D_00245440, D_00245454, D_00245C5C, D_00245C54, D_00245C58);
        break;
    case 17:
        res = sceMcRename(D_0024543C, D_00245440, D_00245854, D_00245454);
        break;
    case 16:
        res = sceMcGetEntSpace(D_0024543C, D_00245440, D_00245454);
        break;
    default:
        res = -1;
        break;
    }

    if (res == 0) {
        D_00245410 = 1;
        D_00245414 = D_0024543C;
        D_00245418 = D_00245440;
        D_0024542C = D_00245438;
        *(u8 *)(D_00245C88 + D_0024543C * 0x14 + D_00245440 * 0x14) = 1;
        D_00245434 = 2;
    } else {
        D_00245434 = 3;
        D_00245435 = 11;
    }
}
