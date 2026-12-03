#ifndef READABLE_OBF_H
#define READABLE_OBF_H
/*
 * 'Obf ' chunk node tree (a model-file chunk loaded by obf_load_tree; the other chunk tags of that file are 'ExpF', 'Gmd ' and
 * 'Part', see func_00169E00). TYPES ONLY (headers are not alias-mapped, see include/engine/graphics/text.h).
 *
 * obf_parse_node walks the chunk stream: per node a header (ObfHeader), a list of item offsets and the item records; the nodes
 * themselves live in a heap block built by obf_load_tree (ObfTree). Every item turns into four GS register writes (TEX0,
 * MIPTBP1, PRMODE, CLAMP as GIF A+D pairs: 64-bit data + register id) so the renderer can send a material as one block.
 * Layout from obf_parse_node, obf_load_tree, obf_free_tree and the two flag walkers.
 */
#include "ps2types.h"

/* Header of a node inside the chunk stream, 0x60 bytes. */
typedef struct ObfHeader {
    s16 child_count;          /* 0x00 */
    s16 item_count;           /* 0x02 entries in the node's item-index list */
    s32 item_block_words;     /* 0x04 size of the item block in 32-bit words */
    u8  _unk_08[0x40];        /* 0x08 */
    f32 sphere[4];            /* 0x48 bounding sphere: centre xyz, radius (copied to ObfNode.sphere) */
    u8  _unk_58[7];           /* 0x58 */
    u8  flags;                /* 0x5F set / cleared by obf_node_set_flags */
} ObfHeader;                  /* 0x60 */

/* One material: four GS register writes. Before obf_parse_node processes it, word 0 of `miptbp1` holds the resource index of
   the texture (-1 = none); afterwards the fields hold the register values. */
typedef struct ObfItem {
    u64 tex0;                 /* 0x00 TEX0_1 / TEX0_2 data */
    u64 tex0_reg;             /* 0x08 6 (TEX0_1) or 7 (TEX0_2) */
    union {
        u64 miptbp1;          /* 0x10 MIPTBP1_1 / _2 data */
        s32 texture_ref;      /*      resource index before parsing, -1 = no texture */
    };
    u64 miptbp1_reg;          /* 0x18 */
    union {
        u64 prmode;           /* 0x20 PRMODE data (register 0x1B) */
        u32 prmode_lo;        /*      bit 0x10 = TME (texturing, toggled by obf_node_set_texturing), 0x40 = ABE, 0x200 = CTXT (context 2) */
    };
    u64 prmode_reg;           /* 0x28 */
    u64 clamp;                /* 0x30 CLAMP_1 / _2 data (WMS bit 0, WMT bit 2) */
    u64 clamp_reg;            /* 0x38 8 (CLAMP_1) or 9 (CLAMP_2) */
} ObfItem;                    /* 0x40 */

/* A node of the tree, 0x40 bytes. Children are consecutive in memory; `last_child` / `next_sibling` link them back to front. */
typedef struct ObfNode {
    f32 sphere[4];            /* 0x00 bounding sphere (centre xyz, radius) */
    ObfHeader *header;        /* 0x10 */
    s32 *item_offsets;        /* 0x14 item positions in the item block, in 4-byte units */
    struct ObfNode **children; /* 0x18 child pointer table (filled back to front); NULL for a leaf */
    struct ObfNode *parent;   /* 0x1C */
    struct ObfNode *last_child;   /* 0x20 */
    struct ObfNode *next_sibling; /* 0x24 previous child of the same parent (0 for the first one) */
    u8 *items;                /* 0x28 item block (ObfItem records at byte offsets from item_offsets[i] * 4) */
    u8  _unk_2C[0x14];        /* 0x2C */
} ObfNode;                    /* 0x40 */

/* Heap block returned by obf_load_tree: 16-byte head, the node array, then the child pointer table. */
typedef struct ObfTree {
    void *chunk;              /* 0x00 the chunk the tree was built from */
    u8   *chunk_body;         /* 0x04 chunk + 0x10: first s16 = number of nodes */
    void *extra;              /* 0x08 0 after obf_load_tree; obf_free_tree frees it when non-NULL */
    ObfNode *root;            /* 0x0C == nodes */
    /* ObfNode nodes[count] follows at 0x10 */
} ObfTree;

#define OBF_ASSERT_OFFSET(type, field, off) \
    _Static_assert(__builtin_offsetof(type, field) == (off), #type "." #field " is not at " #off)

_Static_assert(sizeof(u8 *) == 4, "Obf structures assume 32-bit pointers");
_Static_assert(sizeof(ObfHeader) == 0x60, "ObfHeader size");
OBF_ASSERT_OFFSET(ObfHeader, item_count, 0x02);
OBF_ASSERT_OFFSET(ObfHeader, item_block_words, 0x04);
OBF_ASSERT_OFFSET(ObfHeader, sphere, 0x48);
OBF_ASSERT_OFFSET(ObfHeader, flags, 0x5F);
_Static_assert(sizeof(ObfItem) == 0x40, "ObfItem size");
OBF_ASSERT_OFFSET(ObfItem, miptbp1, 0x10);
OBF_ASSERT_OFFSET(ObfItem, prmode, 0x20);
OBF_ASSERT_OFFSET(ObfItem, clamp, 0x30);
OBF_ASSERT_OFFSET(ObfItem, clamp_reg, 0x38);
_Static_assert(sizeof(ObfNode) == 0x40, "ObfNode size");
OBF_ASSERT_OFFSET(ObfNode, header, 0x10);
OBF_ASSERT_OFFSET(ObfNode, item_offsets, 0x14);
OBF_ASSERT_OFFSET(ObfNode, children, 0x18);
OBF_ASSERT_OFFSET(ObfNode, parent, 0x1C);
OBF_ASSERT_OFFSET(ObfNode, last_child, 0x20);
OBF_ASSERT_OFFSET(ObfNode, next_sibling, 0x24);
OBF_ASSERT_OFFSET(ObfNode, items, 0x28);
OBF_ASSERT_OFFSET(ObfTree, extra, 0x08);
OBF_ASSERT_OFFSET(ObfTree, root, 0x0C);

#endif /* READABLE_OBF_H */
