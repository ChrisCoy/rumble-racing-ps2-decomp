/* @orig func_0012C340 0x0012C340 */
#include "ps2types.h"

extern u32 gs_payload_copy(u32 arg0, u32 arg1); /* func_0012C640 */
extern void gs_ot_add_ref(u32 arg0, u32 arg1); /* func_0012C290 */

/* $s0 reserved: GCC never allocates or saves it, so it is saved by hand in the original's layout. */
register u64 r_s0 __asm__("$16");

/**
 * gs_ot_add_copy - the packet-submit entry point (73 callers): gs_payload_copy(src, qwc) puts `qwc` quadwords from
 * `src` (memory or scratchpad) into the payload buffer, then gs_ot_add_ref(copy, qwc) links them into the current bin.
 * The stack frame and the 128-bit s0 save are part of the original (see the note below): do not simplify them.
 * @orig func_0012C340
 */
/* Calls gs_payload_copy(arg0, arg1) and forwards its result together with arg1
 * to gs_ot_add_ref.  (Original keeps arg1 in $s0 via a 128-bit paddub move;
 * only the low 32 bits are used by the callees.)
 *
 * Stack layout as the original (frame 0x20, sq): s0 at sp+0x00, ra at sp+0x10. 00168580 later copies these
 * never-initialised stack qwords to 001F0B00 / the DMA buffer (tree 00191A80). */
void gs_ot_add_copy(u32 arg0, u32 arg1)
{
    volatile u64 save[2];

    save[0] = r_s0;
    save[1] = 0;
    r_s0 = (u64)(s64)(s32)arg1;
    gs_ot_add_ref(gs_payload_copy(arg0, arg1), (u32)r_s0);
    r_s0 = save[0];
}
