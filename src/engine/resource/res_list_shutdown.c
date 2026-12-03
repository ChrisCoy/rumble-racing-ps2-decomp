/* @orig func_00127C40 0x00127C40 */
#include "ps2types.h"
#include "engine/resource/res.h"

extern void res_remove(void *node);

#define RES_LIST_HEAD (*(ResNode * volatile *)(ps2_gp - 0x1560))
#define RES_LIST_TAIL GP32(-0x1564)

/* Releases and unlinks every node in the kept-resource list, then resets head and tail. */
void res_list_shutdown(void) {
    ResNode *curr;
    ResNode *next;

    curr = RES_LIST_HEAD;
    while (curr != NULL) {
        next = curr->next;
        res_remove(curr);
        curr = next;
    }

    RES_LIST_HEAD = NULL;
    RES_LIST_TAIL = 0;
}
