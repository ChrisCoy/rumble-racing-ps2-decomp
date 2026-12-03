/* @orig func_0018C950 0x0018C950 */
#include "ps2types.h"

extern u32 D_0022AC80;
extern u8 D_0022B1CD;
extern u8 D_001E8A30[];
extern u8 D_0022B1D0[];
extern u8 memcard_open(u32 port, u32 slot, void *path, u32 mode, void *out_fd);

/**
 * Opens the save file (D_001E8A30) on the active memory card port (D_0022AC80).
 * On success (memcard_open == 0), advances state D_0022B1CD to 3 and returns 1.
 *
 * @orig func_0018C950
 */
u32 memcard_open_save_file(void)
{
    if ((u8)memcard_open(D_0022AC80, 0, D_001E8A30, 1, D_0022B1D0) == 0) {
        D_0022B1CD = 3;
        return 1;
    }
    return 0;
}
