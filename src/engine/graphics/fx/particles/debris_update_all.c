/* @orig func_001C2D70 0x001C2D70 */
#include "ps2types.h"

typedef struct DebrisNode {
    struct DebrisNode *next;
} DebrisNode;

extern DebrisNode *D_001F4B94; /* active debris list head */
extern u32 D_001F4B90;         /* ping-pong double-buffer index */
extern void debris_update(DebrisNode *node, f32 dt);
extern void debris_sweep_dead(void);

/* Advances all active debris instances by dt, sweeps expired nodes, and swaps the ping-pong buffer. */
void debris_update_all(f32 dt) {
    DebrisNode *node = D_001F4B94;
    while (node != NULL) {
        debris_update(node, dt);
        node = node->next;
    }
    debris_sweep_dead();
    D_001F4B90 ^= 1;
}
