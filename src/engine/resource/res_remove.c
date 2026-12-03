/* @orig func_00127BA0 0x00127BA0 */
#include "ps2types.h"
#include "engine/resource/res.h"

#define g_res_list_head (*(ResNode * volatile *)(ps2_gp - 0x1560))
#define g_res_list_tail (*(ResNode * volatile *)(ps2_gp - 0x1564))
extern void heap_free(ResNode *node); /* func_00121230 */

/**
 * res_remove - drop a kept resource: run its release function (handler, +8) if it has one, unlink it from the doubly linked list
 * (head gp-0x1560, tail gp-0x1564) and free it. Callers: RR_HandleRPNS, func_00123610, func_00127C40.
 * @orig func_00127BA0
 */
void res_remove(ResNode *node)
{
    if (node->handler != NULL) {
        node->handler(node);
    }
    if (node->prev != NULL) {
        node->prev->next = node->next;
    } else {
        g_res_list_head = node->next;
        if (g_res_list_head != NULL) {
            g_res_list_head->prev = NULL;
        }
    }
    if (node->next != NULL) {
        node->next->prev = node->prev;
    } else {
        g_res_list_tail = node->prev;
        if (g_res_list_tail != NULL) {
            g_res_list_tail->next = NULL;
        }
    }
    heap_free(node);
}
