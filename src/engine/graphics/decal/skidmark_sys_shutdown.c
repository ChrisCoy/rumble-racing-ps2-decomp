/* @orig func_0015E9F0 0x0015E9F0 */
#include "ps2types.h"

typedef struct SkidmarkNode {
    struct SkidmarkNode *next;
} SkidmarkNode;

extern SkidmarkNode *D_000005E0;
extern void skidmark_destroy(SkidmarkNode *emitter);

/* Destroys every active skidmark emitter in the global list. */
void skidmark_sys_shutdown(void) {
    SkidmarkNode *curr = D_000005E0;
    while (curr != NULL) {
        SkidmarkNode *next = curr->next;
        skidmark_destroy(curr);
        curr = next;
    }
}
