/* @orig func_001CB100 0x001CB100 */
#include "ps2types.h"

/*
 * Disassembly notes:
 * 001CB104: 7fbf0000 -> sw $ra, 0($sp) [disassembler misinterpreted standard sw $ra, 0($sp) (afbf0000) or sd $ra, 0($sp)]
 * 001CB148: 7bbf0000 -> lw $ra, 0($sp) / ld $ra, 0($sp)
 * 8f83c304 -> lw $v1, -0x3cfc($gp), which resolves to a pointer global D_001ED9F4 (DAT_001ed9f4).
 * $v1 points to a structure or array.
 * Offset 0x00 is checked and passed to func_00121230(arg), then set to 0 (NULL).
 * Offset 0x10 (i.e. index 4 if words, or offset 0x10) is checked and passed to func_00121230(arg), then set to 0 (NULL).
 */

extern void heap_free(void *ptr);

extern void **D_001ED9F4;

/*
 * Checks two resource/object pointers at offsets 0x00 and 0x10 within the
 * memory block pointed to by D_001ED9F4. If either is non-NULL, frees/cleans
 * it up via func_00121230 and clears the pointer.
 */
void fx_weather_sys_shutdown(void)
{
    void **obj = D_001ED9F4;

    if (obj[0] != NULL) {
        heap_free(obj[0]);
        D_001ED9F4[0] = NULL;
    }

    if (D_001ED9F4[4] != NULL) {
        heap_free(D_001ED9F4[4]);
        D_001ED9F4[4] = NULL;
    }
}
