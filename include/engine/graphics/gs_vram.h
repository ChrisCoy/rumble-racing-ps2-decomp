#ifndef READABLE_GS_VRAM_H
#define READABLE_GS_VRAM_H
/*
 * GS VRAM block allocator (gs_vram_*): a free-list allocator over a linear range of units (GS blocks, 32 per 8 KB page).
 * Instances live at 0x1FD0B0 + n * 0x414 (textures, g_gs_vram_texture_allocs) and gp-0x1490 (D_001F0260, small blocks
 * such as the text palettes). gs_vram_alloc returns offset + base_offset, used as the destination block of
 * sceGsSetDefLoadImage.
 *
 * TYPES ONLY (headers are not alias-mapped, see include/engine/graphics/text.h).
 * Layout from gs_vram_init / gs_vram_alloc / gs_vram_free; every field is pinned by a _Static_assert.
 */
#include "ps2types.h"

#define GS_VRAM_NODES 64

/* The texture allocators: GsVramAlloc objects at this address, GS_VRAM_TEXTURE_ALLOCATORS in use. */
#define GS_VRAM_TEXTURE_ALLOCS_ADDR 0x001FD0B0
#define GS_VRAM_TEXTURE_ALLOCATORS  2
#define GS_VRAM_ALLOC_BYTES         0x414 /* sizeof(GsVramAlloc), the stride of the allocator array (a plain int on purpose) */
#define GS_VRAM_BLOCKS_PER_PAGE     32   /* a page is 64x32 pixels of 32-bit data = 8 KB */

typedef struct GsVramNode {
    struct GsVramNode *next;   /* 0x00 circular list link */
    struct GsVramNode *prev;   /* 0x04 */
    s32 size;                  /* 0x08 units */
    s32 offset;                /* 0x0C first unit (ascending order key of the free list) */
} GsVramNode;                  /* 0x10 */

typedef struct GsVramAlloc {
    GsVramNode *free_list;     /* 0x000 circular list of free blocks, ascending by offset */
    GsVramNode *used_list;     /* 0x004 circular list of live blocks, ascending by offset */
    s32 total_free;            /* 0x008 free units */
    GsVramNode nodes[GS_VRAM_NODES]; /* 0x00C node storage */
    GsVramNode *node_pool;     /* 0x40C head of the circular list of unused nodes */
    s32 base_offset;           /* 0x410 added to offsets (the first unit of the managed range) */
} GsVramAlloc;                 /* 0x414 */

_Static_assert(sizeof(u8 *) == 4, "GsVram types assume 32-bit pointers");
_Static_assert(sizeof(GsVramNode) == 0x10, "GsVramNode size");
_Static_assert(__builtin_offsetof(GsVramNode, size) == 0x08, "GsVramNode.size");
_Static_assert(__builtin_offsetof(GsVramNode, offset) == 0x0C, "GsVramNode.offset");
_Static_assert(__builtin_offsetof(GsVramAlloc, used_list) == 0x004, "GsVramAlloc.used_list");
_Static_assert(__builtin_offsetof(GsVramAlloc, total_free) == 0x008, "GsVramAlloc.total_free");
_Static_assert(__builtin_offsetof(GsVramAlloc, nodes) == 0x00C, "GsVramAlloc.nodes");
_Static_assert(__builtin_offsetof(GsVramAlloc, node_pool) == 0x40C, "GsVramAlloc.node_pool");
_Static_assert(__builtin_offsetof(GsVramAlloc, base_offset) == 0x410, "GsVramAlloc.base_offset");
_Static_assert(sizeof(GsVramAlloc) == GS_VRAM_ALLOC_BYTES, "GsVramAlloc size (the allocator array stride)");

#endif /* READABLE_GS_VRAM_H */
