#include "ps2types.h"

extern void *fx_burst_spawn_ground_ring(void *params);
extern void *D_00001AC4;

/*
 * fx_burst_spawn (@orig func_001A9C80)
 *
 * Allocates a burst FX instance via func_001A86E0(params) and prepends it
 * to the active singly linked list at D_00001AC4 (gp+0x1AC4).
 */
void fx_burst_spawn(void *params)
{
    void **node = (void **)fx_burst_spawn_ground_ring(params);
    if (node != NULL) {
        void *head = D_00001AC4;
        if (head != NULL) {
            *node = head;
        }
        D_00001AC4 = (void *)node;
    }
}
