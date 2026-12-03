#include "ps2types.h"

extern void heap_free(void *ptr); /* func_00121230 */

/*
 * shadow_obj_free (@orig func_001CED40)
 *
 * Frees a projected shadow object if non-NULL.
 */
void shadow_obj_free(void *shadow)
{
    if (shadow != NULL) {
        heap_free(shadow);
    }
}
