/* @orig func_001CD090 0x001CD090 */
#include "ps2types.h"

extern void util_mem_copy(void *dst, const void *src, u32 size);

/* Initializes the team marker RenderObj lighting block (+0xB0) and clears its model/phase fields. */
void team_marker_init(void) {
    util_mem_copy((u8 *)GP32(-0x3c00) + 0xb0, (void *)(ps2_gp + 0xca0), 0xa0);
    *(u32 *)(GP32(-0x3c00) + 0xa0) = 0;
    *(u32 *)(GP32(-0x3c00) + 0x160) = 0;
}
