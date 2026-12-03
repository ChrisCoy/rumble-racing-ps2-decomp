#include "ps2types.h"

extern s32 D_001F1AA4;     /* current word offset into quad batch */
extern u32 D_001F1B60[4];  /* preset GS state qword 1 */
extern u32 D_001F1B70[4];  /* preset GS state qword 0 */
extern u8 *D_001F1B80;     /* quad batch payload base */

/*
 * gs_quad_batch_push_state_a (@orig func_00156140)
 *
 * Appends two preset GS register qwords (D_001F1B70, D_001F1B60) to the
 * active immediate quad batch and advances the word cursor by 8 words.
 */
void gs_quad_batch_push_state_a(void)
{
    s32 qwc = D_001F1AA4 / 4;
    u32 *d0 = (u32 *)(D_001F1B80 + (qwc << 4));
    u32 *d1 = (u32 *)(D_001F1B80 + ((qwc + 1) << 4));

    d0[0] = D_001F1B70[0]; d0[1] = D_001F1B70[1]; d0[2] = D_001F1B70[2]; d0[3] = D_001F1B70[3];
    d1[0] = D_001F1B60[0]; d1[1] = D_001F1B60[1]; d1[2] = D_001F1B60[2]; d1[3] = D_001F1B60[3];
    D_001F1AA4 = (qwc + 2) << 2;
}
