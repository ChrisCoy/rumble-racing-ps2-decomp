/* @orig func_001223A0 0x001223A0 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern s32 sceCdSearchFile(void *out_info, void *buffer);
extern s32 sceCdRead(u32 id, s32 blocks, void *buffer, void *context);
extern void sceCdSync(s32 mode);
extern void sceCdDiskReady(s32 mode);
extern void sceCdGetError(void);
extern void sprintf(void *dst, const char *fmt, ...);
extern void *heap_alloc(u32 size, s32 alignment, u32 flags);

/*
 * Global variables
 */
extern s32 D_001E9760;
extern u8 D_001E9764[];
extern char D_001E7980[];

/*
 * Reads or loads data by searching for an entry matching a path, allocating
 * a 2048-byte aligned buffer, and initiating or performing the transfer.
 */
void *cdrom_load_file(const char *path, s32 *out_size) {
    u8 buffer[64];
    struct {
        u32 id;
        s32 size;
        u8 pad[28];
    } entry;
    s32 i;
    s32 alloc_size;
    void *mem;

    sprintf(buffer, D_001E7980, path);

    for (i = 0; i <= D_001E9760; i++) {
        sceCdDiskReady(0);
        if (sceCdSearchFile(&entry, buffer) != 0) {
            break;
        }
    }

    if (i > D_001E9760) {
        return NULL;
    }

    alloc_size = (entry.size + 0x7FF) & -0x800;
    mem = heap_alloc((u32)alloc_size, 1, 0x40);
    if (mem == NULL) {
        return NULL;
    }

    if (sceCdRead(entry.id, alloc_size / 2048, mem, D_001E9764) == 0) {
        sceCdGetError();
        return mem;
    }

    sceCdSync(0);
    sceCdGetError();

    if (out_size != NULL) {
        *out_size = entry.size;
    }

    return mem;
}
