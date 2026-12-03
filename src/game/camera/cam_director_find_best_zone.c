/* @orig func_0015DDD0 0x0015DDD0 */
#include "ps2types.h"

/* Callee declarations */
extern s32 cam_zone_contains_point(const f32 *pt, const f32 *box);
extern void cam_director_activate_zone(s32 arg0, void *arg1);

/* Struct / Global declarations */
typedef struct Node {
    struct Node *next; /* 0x00 */
    /* ... */
    u8 pad[0x5c];
    s16 score;         /* 0x60 */
} Node;

typedef struct Item {
    u8 pad[0x0c];
    s32 id;            /* 0x0c */
} Item;

/* Globals located in GP area */
extern Node *D_001F1B84;
extern void *D_001F1CC8[];

/**
 * Iterates through a linked list of nodes, finds the highest-scoring candidate
 * that matches the item condition via func_0015DCD0, and updates the slot array.
 */
s32 cam_director_find_best_zone(s32 index, Item *item) {
    s32 maxScore;
    Node *curr;
    Node *bestNode;

    maxScore = -1;
    bestNode = NULL;

    if (item != NULL) {
        curr = D_001F1B84;
        while (curr != NULL) {
            if (cam_zone_contains_point((const f32 *)(item->id + 0xd0), (const f32 *)curr) != 0) {
                if (maxScore < (s32)curr->score) {
                    maxScore = (s32)curr->score;
                    bestNode = curr;
                }
            }
            curr = curr->next;
        }

        if (bestNode != NULL) {
            if (D_001F1CC8[index] != bestNode) {
                cam_director_activate_zone(index, bestNode);
            }
        }
        D_001F1CC8[index] = bestNode;
    }
    return 0; /* orig always returns 0 in $v0 */
}
