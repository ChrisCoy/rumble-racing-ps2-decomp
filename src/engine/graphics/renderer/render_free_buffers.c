/* @orig func_0012DD60 0x0012DD60 */
#include "ps2types.h"

extern void heap_free(void *ptr); /* func_00121230 */

/* Frees the buffers at +0x578 and +0x570 of the object pointed to by gp[-0x7B50] and clears both pointers. */
void render_free_buffers(void) {
    heap_free(*(void **)(GP32(-0x7b50) + 0x578));
    *(void **)(GP32(-0x7b50) + 0x578) = NULL;
    heap_free(*(void **)(GP32(-0x7b50) + 0x570));
    *(void **)(GP32(-0x7b50) + 0x570) = NULL;
}
