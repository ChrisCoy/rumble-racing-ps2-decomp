/* @orig func_0015EA40 0x0015EA40 */
#include "ps2types.h"

typedef struct SkidmarkNode {
    struct SkidmarkNode *next;
} SkidmarkNode;

extern SkidmarkNode *D_001F1CD0; /* $gp+0x5E0 */
extern void skidmark_update_car(SkidmarkNode *emitter, f32 dt);

/* Steps every active skidmark emitter in the global list by dt. */
void skidmark_sys_update(f32 dt) {
    SkidmarkNode *curr = D_001F1CD0;
    while (curr != NULL) {
        skidmark_update_car(curr, dt);
        curr = curr->next;
    }
}
