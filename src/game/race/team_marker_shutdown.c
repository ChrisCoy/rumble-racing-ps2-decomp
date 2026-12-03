/* @orig func_001CD0D0 0x001CD0D0 */
#include "ps2types.h"

typedef struct TeamMarkerObj {
    u8  _pad_00[0xa0];
    s32 o3d_handle; /* 0xA0 */
} TeamMarkerObj;

extern TeamMarkerObj *D_001EDAF0;

/* Detaches the team marker's 'o3d ' model handle on mode shutdown. */
void team_marker_shutdown(void)
{
    s32 *handle = &D_001EDAF0->o3d_handle;
    if (*handle != 0) {
        *handle = 0;
    }
}
