/* @orig func_001C2F00 0x001C2F00 */
#include "ps2types.h"

extern void debris_free(void *node);
extern void *D_000034A4; /* active debris list head ($gp+0x34A4) */

/* Frees every debris instance in the global list and clears the list head. */
void debris_clear_all(void) {
    void **node = (void **)D_000034A4;
    while (node != 0) {
        void **next = (void **)*node;
        debris_free(node);
        node = next;
    }
    D_000034A4 = 0;
}
