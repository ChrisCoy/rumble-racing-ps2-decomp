#include "ps2types.h"

extern void *fx_obj_create_particles(void *def); /* func_001300F0 */
extern void *D_001F0F14; /* active 3D FX object list head */

/* Spawns a 3D FX object via func_001300F0 and prepends it to the active list D_001F0F14. */
void *fx_obj_spawn(void *def)
{
    void **obj = (void **)fx_obj_create_particles(def);
    if (obj != NULL) {
        if (D_001F0F14 != NULL) {
            *obj = D_001F0F14;
        }
        D_001F0F14 = obj;
    }
    return obj;
}
