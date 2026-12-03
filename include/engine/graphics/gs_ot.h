#ifndef READABLE_GS_OT_H
#define READABLE_GS_OT_H
/*
 * GS ordering-table / packet manager (the object behind g_gs_ot, D_001E9AB4, $gp-0x7C3C; gs_ot_init builds it).
 *
 * TYPES ONLY (headers are not alias-mapped, see include/engine/graphics/text.h): never declare g_gs_ot or any other aliased
 * symbol here; each .c keeps its own `extern GsOtMgr *g_gs_ot;`.
 *
 * Layout, from gs_ot_init and the gs_ot_* / gs_payload_* functions:
 *   - one allocation of 0x3C9B20 bytes = 8 layers (2 frames x 4) | 2 x 5 kick tags | 2 payload buffers of 0x138800
 *   - a layer is a depth-sorted display list: 1023 DMA tags used as depth bins (each linked NEXT to the following tag),
 *     an end tag -> a RET tag, a pool of 32-byte REF nodes that gs_ot_add_ref hands out, and the insertion state
 *   - a frame's kick tags are 4 CALL tags (one per layer) + 1 END; gs_ot_kick points VIF1 DMA at them
 * Unproven fields are `unk_XX` / `_unk_XX`. Every named field is pinned by a _Static_assert.
 */
#include "ps2types.h"

#define GS_OT_FRAMES        2
#define GS_OT_LAYERS        4        /* layers per frame (likely one per split-screen viewport) */
#define GS_OT_BINS          0x3FF    /* depth bins per layer */
#define GS_OT_LAYER_BYTES   0x2B150
#define GS_OT_NODE_BYTES    0x27100  /* REF node pool at the start of a layer (32-byte nodes) */
#define GS_OT_BINS_OFFSET   0x27100  /* GsOtLayer.bins; added explicitly where `&layer->bins[i]` does not match */
#define GS_OT_PAYLOAD_BYTES 0x138800 /* one frame's payload buffer */
#define GS_OT_KICK_BYTES    0x50     /* a frame's kick tags: 4 CALL + 1 END */
#define GS_OT_SORT_TYPE_OFFSET 0x2B110 /* GsOtLayer.sort_type; added explicitly where `layer->sort_type` does not match */

/* DMA tag IDs (bits 28..30 of the tag word) the ordering table uses. */
#define GS_DMATAG_NEXT      0x20000000ULL
#define GS_DMATAG_REF       0x30000000ULL
#define GS_DMATAG_CALL      0x50000000ULL
#define GS_DMATAG_RET       0x60000000ULL
#define GS_DMATAG_END       0x70000000ULL

/* The single allocation made by gs_ot_init: layers | kick tags | payload buffers. */
#define GS_OT_KICK_OFFSET   (GS_OT_FRAMES * GS_OT_LAYERS * GS_OT_LAYER_BYTES)
#define GS_OT_ALLOC_BYTES   (GS_OT_KICK_OFFSET + GS_OT_FRAMES * GS_OT_KICK_BYTES + GS_OT_FRAMES * GS_OT_PAYLOAD_BYTES)

/* A DMA tag slot: the tag word (ID in bits 28..30) in the low word, the address in the next word. */
typedef struct GsDmaTag {
    u64 tag;
    u64 pad;
} GsDmaTag;                             /* 0x10 */

typedef struct GsOtLayer {
    u8       node_pool[GS_OT_NODE_BYTES]; /* 0x00000 32-byte REF nodes (gs_ot_add_ref) */
    GsDmaTag bins[GS_OT_BINS];            /* 0x27100 the depth bins */
    GsDmaTag end_tag;                     /* 0x2B0F0 NEXT -> ret_tag */
    GsDmaTag ret_tag;                     /* 0x2B100 RET (0x60000000), written by gs_ot_init */
    s32      sort_type;                   /* 0x2B110 depth mapping: 0 fixed, 1/2 linear, 4 perspective 1/z */
    u32    **insert_link;                 /* 0x2B114 -> the link field of the current insertion point (one of the three below) */
    u32     *insert_flag;                 /* 0x2B118 -> its flag field */
    u32     *depth_link;                  /* 0x2B11C mode 0: bin tag for the current depth */
    u32      depth_flag;                  /* 0x2B120 */
    u32     *head_link;                   /* 0x2B124 mode 1: first bin */
    u32      head_flag;                   /* 0x2B128 */
    u32     *tail_link;                   /* 0x2B12C mode 2: end tag */
    u32      tail_flag;                   /* 0x2B130 */
    f32      depth_min;                   /* 0x2B134 init -10.0 */
    f32      depth_max;                   /* 0x2B138 init 2048.0 */
    s32      min_bin;                     /* 0x2B13C lowest bin used, -1 = none */
    s32      max_bin;                     /* 0x2B140 highest bin used, -1 = none */
    u32     *node_cursor;                 /* 0x2B144 next free node in node_pool */
    u8       _unk_2B148[8];               /* 0x2B148 */
} GsOtLayer;                              /* 0x2B150 */

typedef struct GsOtMgr {
    GsOtLayer *layers;                    /* 0x00 GS_OT_FRAMES * GS_OT_LAYERS layers */
    u32        kick_tags;                 /* 0x04 address of the kick tags, per frame 4 CALL + 1 END (0x50 bytes); a u32 on purpose
                                                 (a pointer type changes the register allocation in gs_ot_kick) */
    GsOtLayer *current;                   /* 0x08 selected layer (gs_ot_select_layer) */
    s32        layer;                     /* 0x0C */
    s32        layer_offset;              /* 0x10 added to layer when selecting */
    s32        frame;                     /* 0x14 frame slot 0/1 */
    u8        *payload_pool;              /* 0x18 2 payload buffers of 0x138800 bytes */
    union {
        u32 payload_base;                 /* 0x1C address of the current frame's payload buffer */
        u8 *payload_base_ptr;             /* the same word as a pointer */
    };                                    /* two views on purpose: gs_payload_cursor only matches with the u32, gs_payload_commit
                                             only with the pointer (the type changes GCC's register allocation / operand order) */
    s32        payload_offset;            /* 0x20 quadwords already used */
    u8         mode;                      /* 0x24 0 = depth sorted, 1 = head list, 2 = tail list */
    u8         _unk_25[3];                /* 0x25 */
    f32        depth;                     /* 0x28 depth value for mode 0 */
} GsOtMgr;                                /* 0x2C */

/* For code that must keep the original untyped access shape (u32 words / byte offsets): named offsets from the structs. */
#define GS_OT_MGR_WORD(field)   (__builtin_offsetof(GsOtMgr, field) / 4)  /* index into the manager viewed as u32[] */
#define GS_OT_LAYER_OFS(field)  __builtin_offsetof(GsOtLayer, field)

#define GS_OT_ASSERT_OFFSET(type, field, off) \
    _Static_assert(__builtin_offsetof(type, field) == (off), #type "." #field " is not at " #off)

_Static_assert(sizeof(u8 *) == 4, "GsOtMgr assumes 32-bit pointers");
_Static_assert(sizeof(GsDmaTag) == 0x10, "GsDmaTag size");
_Static_assert(sizeof(GsOtLayer) == GS_OT_LAYER_BYTES, "GsOtLayer size");
GS_OT_ASSERT_OFFSET(GsOtLayer, bins, GS_OT_BINS_OFFSET);
GS_OT_ASSERT_OFFSET(GsOtLayer, end_tag, 0x2B0F0);
GS_OT_ASSERT_OFFSET(GsOtLayer, ret_tag, 0x2B100);
GS_OT_ASSERT_OFFSET(GsOtLayer, sort_type, GS_OT_SORT_TYPE_OFFSET);
GS_OT_ASSERT_OFFSET(GsOtLayer, insert_link, 0x2B114);
GS_OT_ASSERT_OFFSET(GsOtLayer, insert_flag, 0x2B118);
GS_OT_ASSERT_OFFSET(GsOtLayer, depth_link, 0x2B11C);
GS_OT_ASSERT_OFFSET(GsOtLayer, depth_flag, 0x2B120);
GS_OT_ASSERT_OFFSET(GsOtLayer, head_link, 0x2B124);
GS_OT_ASSERT_OFFSET(GsOtLayer, head_flag, 0x2B128);
GS_OT_ASSERT_OFFSET(GsOtLayer, tail_link, 0x2B12C);
GS_OT_ASSERT_OFFSET(GsOtLayer, tail_flag, 0x2B130);
GS_OT_ASSERT_OFFSET(GsOtLayer, depth_min, 0x2B134);
GS_OT_ASSERT_OFFSET(GsOtLayer, depth_max, 0x2B138);
GS_OT_ASSERT_OFFSET(GsOtLayer, min_bin, 0x2B13C);
GS_OT_ASSERT_OFFSET(GsOtLayer, max_bin, 0x2B140);
GS_OT_ASSERT_OFFSET(GsOtLayer, node_cursor, 0x2B144);
GS_OT_ASSERT_OFFSET(GsOtMgr, layers, 0x00);
GS_OT_ASSERT_OFFSET(GsOtMgr, kick_tags, 0x04);
GS_OT_ASSERT_OFFSET(GsOtMgr, current, 0x08);
GS_OT_ASSERT_OFFSET(GsOtMgr, layer, 0x0C);
GS_OT_ASSERT_OFFSET(GsOtMgr, layer_offset, 0x10);
GS_OT_ASSERT_OFFSET(GsOtMgr, frame, 0x14);
GS_OT_ASSERT_OFFSET(GsOtMgr, payload_pool, 0x18);
GS_OT_ASSERT_OFFSET(GsOtMgr, payload_base, 0x1C);
GS_OT_ASSERT_OFFSET(GsOtMgr, payload_offset, 0x20);
GS_OT_ASSERT_OFFSET(GsOtMgr, mode, 0x24);
GS_OT_ASSERT_OFFSET(GsOtMgr, depth, 0x28);

#endif /* READABLE_GS_OT_H */
