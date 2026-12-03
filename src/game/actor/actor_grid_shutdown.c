/* @orig func_0016D670 0x0016D670 */
#include "ps2types.h"

extern void heap_free(void *ptr);
extern void *D_001F2600; /* actor spatial-hash bucket array */

/* Frees the actor spatial-hash sector bucket array if allocated and clears D_001F2600. */
void actor_grid_shutdown(void)
{
    void *ptr = D_001F2600;
    if (ptr != NULL) {
        heap_free(ptr);
        D_001F2600 = NULL;
    }
}
