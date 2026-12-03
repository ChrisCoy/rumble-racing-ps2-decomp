/* @orig func_0012FAD0 0x0012FAD0 */
#include "ps2types.h"

/* Forward declarations */
void fx_emitters_snap_to_ground(void);
extern s32 track_ai_find_nearest_node(void *ptr, s32 mode);
extern f32 track_query_ground(void *dst, void *vec, void *ref);

/* Global pointers accessed via $gp */
extern void *D_001F0F10; /* -0x7e0($gp) -> head of linked list */
extern u8 *D_001F2740;   /* 0x1050($gp) -> array of 32-byte structs/vectors */

struct Node {
    struct Node *next;
    u8 *data;
};

struct Vec4 {
    f32 x;
    f32 y;
    f32 z;
    f32 w;
};

/*
 * Iterates through a linked list of objects. For each element where
 * data[0x110] is zero, queries func_00175000 on data + 0x150.
 * If successful (index >= 0), copies a 3D vector from an indexed array, sets w=1.0,
 * and calls func_00162670 to compute a float stored at data + 0xf0,
 * and clears data + 0x10c to 0.
 */
void fx_emitters_snap_to_ground(void) {
    struct Node *node = (struct Node *)D_001F0F10;

    while (node != NULL) {
        u8 *data = node->data;

        if (*(s32 *)(data + 0x110) == 0) {
            s32 index = track_ai_find_nearest_node(data + 0x150, 1);
            if (index >= 0) {
                struct Vec4 vec;
                f32 *src = (f32 *)(D_001F2740 + (index << 5));

                vec.x = src[1];
                vec.y = src[2];
                vec.z = src[3];
                vec.w = 1.0f; /* 0x3f800000 */

                f32 ret = track_query_ground(data + 0x110, &vec, data + 0x100);
                *(f32 *)(data + 0xf0) = ret;
                *(s32 *)(data + 0x10c) = 0;
            }
        }

        node = node->next;
    }
}
