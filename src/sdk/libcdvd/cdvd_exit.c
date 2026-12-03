/* @orig func_0010FCF0 0x0010FCF0 */
#include "ps2types.h"

extern volatile s32 D_001DBFF4;
extern volatile s32 D_001DBFF8;
extern volatile s32 D_001DBFFC;
extern volatile s32 D_001DC000;
extern volatile s32 D_001DC038;
extern s32 DeleteSema(s32 sema);
extern s32 SignalSema(s32 sema);

void cdvd_exit(void)
{
    if (D_001DBFF4 != 0) {
        D_001DC038 = -1;
        SignalSema(D_001DC000);
    }
    DeleteSema(D_001DBFF8);
    DeleteSema(D_001DBFFC);
    DeleteSema(D_001DC000);
}
