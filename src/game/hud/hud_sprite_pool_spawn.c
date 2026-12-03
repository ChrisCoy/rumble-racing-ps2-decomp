/* @orig func_001D6510 0x001D6510 */
#include "ps2types.h"

// Forward declarations of structs
struct ListNode {
    struct ListNode *next; // 0x00
    struct ListNode *prev; // 0x04
    u8 data[1];            // 0x08...
};

struct ListHeader {
    u32 unk00;
    struct ListNode *head; // 0x04
    struct ListNode *free; // 0x08
    u32 unk0C;
    s32 count;             // 0x10
    s32 freeCount;         // 0x14
};

struct ConfigObj {
    u8 pad[0x48];
    u32 paramVal;          // 0x48
};

struct TargetStruct;
struct Unk1D61B0;
struct Unk001D6780;

// Function prototypes
extern void util_mem_copy(void *dst, struct ConfigObj *src, u32 size);
extern void hud_sprite_sub_set_param(struct Unk1D61B0 *obj, u32 value);
extern void hud_sprite_sub_clear_blink(struct Unk001D6780 *obj);
extern void hud_tween_ring_reset(struct TargetStruct *obj);

/*
 * func_001D6510:
 * Pops a node from the free list (offset 0x08) of the manager structure,
 * unlinks it or clears free list if single element, inserts it into the active
 * list (offset 0x04), adjusts counters, and initializes its subcomponents.
 * Returns the unlinked/allocated node.
 */
struct ListNode *hud_sprite_pool_spawn(struct ListHeader *mgr, struct ConfigObj *config) {
    struct ListNode *node = mgr->free;

    if (node == node->next) {
        mgr->free = NULL;
    } else {
        mgr->free = node->next;
        node->prev->next = node->next;
        node->next->prev = node->prev;
        node->prev = node;
        node->next = node;
    }

    mgr->freeCount--;

    if (mgr->head != NULL) {
        node->next = mgr->head;
        node->prev = mgr->head->prev;
        if (mgr->head->prev != NULL) {
            mgr->head->prev->next = node;
        }
        mgr->head->prev = node;
    }

    mgr->head = node;
    mgr->count++;

    util_mem_copy((u8 *)node + 0x08, config, 0x50);
    hud_sprite_sub_set_param((struct Unk1D61B0 *)((u8 *)node + 0x11f0), config->paramVal);
    hud_sprite_sub_clear_blink((struct Unk001D6780 *)((u8 *)node + 0x11f0));
    hud_tween_ring_reset((struct TargetStruct *)((u8 *)node + 0x60));

    return node;
}
