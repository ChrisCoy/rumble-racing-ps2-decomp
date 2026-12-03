/* @orig func_00160130 0x00160130 */
#include "ps2types.h"

typedef struct TrackDataHdr {
    u32   _unk_00;
    void *sub_alloc; /* 0x04 */
} TrackDataHdr;

extern TrackDataHdr *D_001F1EBC; /* active 'Trck' pointer */
extern void heap_free(void *ptr);
extern void track_free_render_items(void);

/* Frees the track sub-allocation if present, clears D_001F1EBC, and tears down track state. */
void track_sys_shutdown(void) {
    if (D_001F1EBC != NULL && D_001F1EBC->sub_alloc != NULL) {
        heap_free(D_001F1EBC->sub_alloc);
    }
    D_001F1EBC = NULL;
    track_free_render_items();
}
