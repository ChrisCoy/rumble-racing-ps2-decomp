/* @orig func_001D5F50 0x001D5F50 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern u32 hud_sprite_node_update(void *arg0, u8 *obj, void *arg2, void *arg3, f32 f12);

/*
 * Node and List structures inferred from R5900 disassembly:
 * Node:
 *   +0x00: next (or prev/next circular linked list pointers)
 *   +0x04: prev
 *
 * List / Manager struct:
 *   +0x04: active_head / active_list
 *   +0x08: inactive_head / free_list
 *   +0x10: active_count
 *   +0x14: inactive_count
 */
struct ListNode {
    struct ListNode *next;
    struct ListNode *prev;
};

struct ListHeader {
    u32 unk00;
    struct ListNode *active;
    struct ListNode *inactive;
    u32 unk0c;
    s32 count;
    s32 inactive_count;
};

/*
 * func_001D5F50
 *
 * Iterates through active list elements, calls func_001D5E30 for each node with
 * a float parameter. If func_001D5E30 returns non-zero, removes the node from
 * the active list and inserts it into the inactive list.
 */
void hud_sprite_pool_update(struct ListHeader *list, void *param, f32 param_f)
{
    s32 count;
    struct ListNode *curr;

    count = list->count;
    curr = list->active;

    while (count > 0) {
        struct ListNode *next;
        u32 cond = hud_sprite_node_update(list, (u8 *)curr, param, 0 /* $a3 unused by callee */, param_f) & 0xFF;

        next = curr->next;
        if (cond != 0) {
            if (curr == next) {
                list->active = NULL;
            } else {
                if (curr == list->active) {
                    list->active = next;
                }
                curr->prev->next = curr->next;
                curr->next->prev = curr->prev;
                curr->prev = curr;
                curr->next = curr;
            }

            list->count--;

            if (list->inactive != NULL) {
                curr->next = list->inactive;
                curr->prev = list->inactive->prev;
                if (list->inactive->prev != NULL) {
                    list->inactive->prev->next = curr;
                }
                list->inactive->prev = curr;
            }
            list->inactive = curr;
            list->inactive_count++;
        }

        count--;
        curr = next;
    }
}
