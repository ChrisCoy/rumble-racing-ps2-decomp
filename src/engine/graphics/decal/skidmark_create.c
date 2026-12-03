/* @orig func_0015E820 0x0015E820 */
#include "ps2types.h"

typedef struct SkidmarkNode {
    struct SkidmarkNode *next;
} SkidmarkNode;

extern SkidmarkNode *D_000005E0; /* active skidmark emitter list head ($gp+0x5E0) */
extern void *heap_alloc(u32 size, u32 type, u32 align);
extern void heap_free(void *ptr);
extern s32 skidmark_init(void *emitter, s32 cfg);

/* Allocates and initializes a 0x630-byte skidmark emitter and prepends it to the global list. */
void *skidmark_create(s32 cfg) {
    SkidmarkNode *emitter = (SkidmarkNode *)heap_alloc(0x630, 2, 0x40);
    if (emitter != NULL) {
        if (skidmark_init(emitter, cfg) != 0) {
            if (D_000005E0 != NULL) {
                emitter->next = D_000005E0;
            }
            D_000005E0 = emitter;
            return emitter;
        }
        heap_free(emitter);
    }
    return NULL;
}
