/* @orig func_001D6080 0x001D6080 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern void *heap_alloc(u32 size, u32 align_or_flags, u32 extra);
extern void hud_sprite_node_init_sub(void *mgr, void *node);

struct ListNode {
    struct ListNode *next;
    struct ListNode *prev;
    u8 data[0x1840 - 8];
};

struct ListManager {
    struct ListNode *buffer;     /* 0x00 */
    u32 field_4;                 /* 0x04 */
    struct ListNode *head;       /* 0x08 */
    u32 count_init;              /* 0x0c */
    u32 field_10;                /* 0x10 */
    s32 count;                   /* 0x14 */
};

/*
 * func_001D6080:
 * Initializes a pool / doubly-linked list of 40 (0x28) elements of size 0x1840,
 * allocates memory via func_00120E60, links them, and initializes each node with func_001D6070.
 */
void hud_sprite_pool_init(struct ListManager *mgr)
{
    struct ListNode *node;
    s32 i;

    mgr->count_init = 40;
    mgr->buffer = (struct ListNode *)heap_alloc(0x3CA00, 2, 0x10);
    mgr->field_4 = 0;
    mgr->head = NULL;

    node = mgr->buffer;
    for (i = 0; i < 40; i++) {
        node->next = node;
        node->prev = node;

        if (mgr->head != NULL) {
            node->next = mgr->head;
            node->prev = mgr->head->prev;
            if (mgr->head->prev != NULL) {
                mgr->head->prev->next = node;
            }
            mgr->head->prev = node;
        }

        mgr->head = node;
        node = (struct ListNode *)((u8 *)node + 0x1840);
    }

    mgr->count = 40;
    mgr->field_10 = 0;

    node = mgr->head;
    for (i = mgr->count; i > 0; i--) {
        hud_sprite_node_init_sub(mgr, node);
        node = node->next;
    }
}
