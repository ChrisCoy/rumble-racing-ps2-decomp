/* @orig func_0015D560 0x0015D560 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern void cam_target_rig_shutdown(void);
extern void heap_free(void *ptr);

/*
 * Global variables referenced via $gp:
 * $gp offset 0x494 -> 0x001F1B84 (linked list head)
 * $gp offset 0x4E8 -> 0x001F1BD8 (array of s32)
 * $gp offset 0x550 -> 0x001F1C40 (array of structs, stride 0x30, byte at offset 0x2C)
 * $gp offset 0x9C8 -> 0x001F20B8 (count)
 *
 * Target buffer at 0x00228640
 */
struct Node {
    struct Node *next;
};

struct EntryData {
    u8 pad[0x2C];
    u8 val;
    u8 pad2[3];
};

extern struct Node *D_001F1B84;
extern s32 D_001F1BD8[];
extern struct EntryData D_001F1C40[];
extern s32 D_001F20B8;
extern u8 D_00228640[];

/*
 * func_0015D560
 * Cleans up a linked list of items, clears the list head pointer, and
 * initializes byte values in an output buffer based on config tables.
 */
void cam_director_sys_shutdown(void) {
    struct Node *curr;
    s32 count;
    s32 i;

    cam_target_rig_shutdown();

    curr = D_001F1B84;
    while (curr != NULL) {
        struct Node *next = curr->next;
        heap_free(curr);
        curr = next;
    }

    D_001F1B84 = NULL;
    count = D_001F20B8;

    for (i = 0; i < count; i++) {
        u8 val;
        if (D_001F1BD8[i] == -1) {
            val = D_001F1C40[i].val;
        } else {
            val = (u8)D_001F1BD8[i];
        }

        if (count >= 2) {
            D_00228640[i + 0x23E] = val;
        } else {
            D_00228640[i + 0x23D] = val;
        }

        if (D_00228640[i + 0x23D] < 3 || D_00228640[i + 0x23D] > 6) {
            D_00228640[i + 0x23D] = 3;
        }
    }
}
