/* @orig func_001C2DD0 0x001C2DD0 */
#include "ps2types.h"

extern void render_flush_dirty_state(void); /* func_0012DF70 */
extern void gs_ot_add_copy(u32 src, u32 qwc); /* func_0012C340 */
extern void debris_render(void *obj); /* func_001C2C70 */

struct Node {
    struct Node *next;
};

/* render state pointer lives at gp-0x7B50 and is re-read after every store/call */
#define STATE ((u8 *)GP32(-0x7B50))
#define F64(p, o) (*(volatile u64 *)((p) + (o)))
#define F32(p, o) (*(volatile u32 *)((p) + (o)))
#define F8(p, o)  (*(volatile u8  *)((p) + (o)))

void debris_render_all(void)
{
    struct Node *node = (struct Node *)GP32(0x34A4);
    u8 *s = STATE;

    F64(s, 0x280) = 0x44;
    F64(s, 0x330) |= 0x40000;
    F64(s, 0x340) = 0x44;
    F64(s, 0x3F0) |= 0x40000;
    F8(STATE, 0x5B0) = 0x40;
    F8(STATE, 0x5B4) = 0x80;
    s = STATE;
    F8(s, 0x5B1) = (F8(s, 0x5B1) & 0x7F) | 0x80;
    s = STATE;
    F64(s, 0x600) |= 0x80000;

    render_flush_dirty_state();

    s = STATE;
    if (F32(s, 0x608) != 0) {
        gs_ot_add_copy(F32(s, 0x574), F32(s, 0x608));
        s = STATE;
        F32(s, 0x610) = F32(s, 0x610) + F32(s, 0x608);
        s = STATE;
        F32(s, 0x574) = F32(s, 0x570) + F32(s, 0x614) * 160000 + F32(s, 0x610) * 16;
        F32(STATE, 0x608) = 0;
    }

    while (node != NULL) {
        debris_render(node);
        node = node->next;
    }
}
