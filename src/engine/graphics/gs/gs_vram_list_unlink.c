/* @orig func_0012AD80 0x0012AD80 */
#include "ps2types.h"
#include "engine/graphics/gs_vram.h"

/* The links are volatile in the original; keep that (a plain GsVramNode would compile differently). */
typedef struct GsVramVolatileNode {
    struct GsVramVolatileNode * volatile next;
    struct GsVramVolatileNode * volatile prev;
} GsVramVolatileNode;

/**
 * gs_vram_list_unlink - take a node out of its list and leave it as a one-element circular list (next = prev = itself).
 * @orig func_0012AD80
 */
void gs_vram_list_unlink(GsVramNode *list_node) {
    GsVramVolatileNode *node = (GsVramVolatileNode *)list_node;
    node->prev->next = node->next;
    node->next->prev = node->prev;
    node->prev = node;
    node->next = node;
}
