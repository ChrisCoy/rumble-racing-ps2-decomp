#include "ps2types.h"

extern void shadow_obj_free(void *aux); /* func_001CED40 */

/* Releases the optional auxiliary render sub-object at +0x7C of a RenderObj. */
void render_obj_destroy(u8 *obj)
{
    void *aux = *(void **)(obj + 0x7c);
    if (aux != NULL) {
        shadow_obj_free(aux);
    }
}
