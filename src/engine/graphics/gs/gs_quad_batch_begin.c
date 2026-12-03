#include "ps2types.h"

extern volatile u32 D_001F1B80;
extern u32 D_001F1AA4;
extern u32 gs_payload_cursor(s32 max_qwc); /* func_0012C750 */

/*
 * gs_quad_batch_begin (@orig func_001561E0)
 *
 * Opens a GS immediate quad batch by reserving up to 5000 qwords from the
 * ordering-table payload buffer and reserving 1 header qword (4 words).
 */
u32 gs_quad_batch_begin(void)
{
    D_001F1B80 = gs_payload_cursor(5000);
    D_001F1AA4 = 4;
    return D_001F1B80;
}
