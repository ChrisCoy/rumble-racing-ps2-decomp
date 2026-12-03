#include "ps2types.h"

extern void fx_burst_destroy(u32 *node);

/*
 * fx_burst_sweep_dead (@orig func_001A9CC0)
 *
 * Walks the active burst FX list at gp+0x1AC4, unlinking and destroying
 * any instance whose flags word (+4) has bit 31 (dead) set.
 */
void fx_burst_sweep_dead(void)
{
    u32 *node = (u32 *)GP32(0x1AC4);
    u32 *prev = NULL;

    while (node != NULL) {
        u32 *next = (u32 *)node[0];
        if ((s32)node[1] < 0) {
            if (prev != NULL) {
                prev[0] = (u32)next;
            } else {
                GP32(0x1AC4) = (u32)next;
            }
            fx_burst_destroy(node);
        } else {
            prev = node;
        }
        node = next;
    }
}
