/* @orig func_00125D30 0x00125D30 */
#include "ps2types.h"

extern u8 D_001EF644;  /* -0x20ac($gp): stream read inhibit flag */
extern s8 D_001EF9D5;  /* -0x1d1b($gp): async CD read in-flight flag */
extern void res_dispatch_chunks(void); /* func_00124A00 */

/**
 * stream_drain_reads - inhibit new CD reads and pump res_dispatch_chunks until any in-flight read finishes.
 *
 * Caller: audio_reset_and_send_cmd.
 * @orig func_00125D30
 */
void stream_drain_reads(void)
{
    D_001EF644 = 1;
    do {
        res_dispatch_chunks();
    } while (D_001EF9D5 != 0);
    D_001EF644 = 0;
}
