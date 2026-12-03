#include "ps2types.h"

typedef struct PropBoundsNode {
    u8                     pad_00[0xA0];
    u8                     render_obj[0x90]; /* +0x0A0 */
    f32                    min_x;            /* +0x130 */
    f32                    min_z;            /* +0x134 */
    f32                    max_x;            /* +0x138 */
    f32                    max_z;            /* +0x13C */
    u8                     pad_140[0x34];
    struct PropBoundsNode *next;             /* +0x174 */
} PropBoundsNode;

#define PROP_BOUNDS_LIST ((PropBoundsNode *)GP32(0x1FF8))

extern void scene_queue_object(void *render_obj, s32 lod_level); /* func_0016BA20 */

/* Queues every bounds-culled track prop whose XZ AABB contains `eye_pos`. */
void prop_queue_bounds(f32 *eye_pos)
{
    PropBoundsNode *node;
    f32 pos_x;
    f32 pos_z;

    pos_z = eye_pos[2];
    pos_x = eye_pos[0];

    node = PROP_BOUNDS_LIST;
    while (node != NULL) {
        if (node->min_x <= pos_x && pos_x <= node->max_x &&
            node->min_z <= pos_z && pos_z <= node->max_z) {
            scene_queue_object(&node->render_obj, -1);
        }
        node = node->next;
    }
}
