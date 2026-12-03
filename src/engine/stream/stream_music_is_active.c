/* @orig func_00126660 0x00126660 */
#include "ps2types.h"

extern u8 D_001EF774; /* VAGM music ring state */

/**
 * stream_music_is_active - return non-zero if the VAGM music ring (D_001EF774) is active.
 *
 * 5 callers.
 * @orig func_00126660
 */
u8 stream_music_is_active(void) {
    return D_001EF774 != 0;
}
