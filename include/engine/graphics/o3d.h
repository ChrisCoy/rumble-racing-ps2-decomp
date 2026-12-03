#ifndef READABLE_O3D_H
#define READABLE_O3D_H
/*
 * 'o3d' / 'o3da' model files (handlers RR_HandleO3d / RR_HandleO3da): a stream of chunks, each starting with a 4-byte tag and a
 * 4-byte size (the next chunk is at chunk + size). TYPES ONLY (headers are not alias-mapped, see include/engine/graphics/text.h).
 *
 *   'Obf '  frame / node tree with an id (obf.h); loaded by obf_load_tree, the tree pointer is stored at chunk + 0xC
 *   'Part'  starts a part, +8 = its index
 *   'ExpF'  the part's draw packets: count at +8, bitmask at +0xC, then `count` O3dPacket records
 *   'Gmd '  the part descriptor (O3dPart): four Obf ids (+0x10) and four more (+0x20) that become node pointers
 * o3d_parse_chunks links the parts into a list (newest first) and returns it.
 *
 * Layout from o3d_parse_chunks, o3d_part_link_trees and o3d_expf_build_packets.
 */
#include "ps2types.h"

#define O3D_TAG_OBF  0x4F626620  /* 'Obf ' */
#define O3D_TAG_EXPF 0x45787046  /* 'ExpF' */
#define O3D_TAG_GMD  0x476D6420  /* 'Gmd ' */
#define O3D_TAG_PART 0x50617274  /* 'Part' */
#define O3D_TAG_O3DA 0x6F336461  /* 'o3da' magic of the multi-buffer container (o3d_release) */

/* GIF tags of one packet record */
#define O3D_GIFTAG_AD4    0x1000000000000004ULL  /* NLOOP 4, PACKED, NREG 1, REGS = A+D (0xE in the second word) */
#define O3D_GIFTAG_VERTS  0x3001C00000008048ULL  /* NLOOP 0x48, EOP, PRE, PRIM = triangle, PACKED, NREG 3, REGS = ST RGBAQ XYZ2 (0x412) */
#define O3D_GIFREGS_AD    0x0EULL
#define O3D_GIFREGS_VERTS 0x412ULL

#define O3D_PACKET_BYTES 0x7F0

/* The 'Gmd ' chunk of a part, after loading. */
typedef struct O3dPart {
    u32 tag;                  /* 0x00 */
    u32 size;                 /* 0x04 */
    struct O3dPart *next;     /* 0x08 next part of the list (set by o3d_parse_chunks) */
    u32 data;                 /* 0x0C a file offset until o3d_part_link_trees turns it into the address chunk + offset + 0x10 */
    void *trees[4];           /* 0x10 Obf ids before linking, node trees (ObfTree.root) afterwards */
    void *trees2[4];          /* 0x20 same, an id < 0 means none */
    u8   _unk_30[0x38];       /* 0x30 */
    void *expf;               /* 0x68 the part's 'ExpF' chunk */
    u8   _unk_6C[2];          /* 0x6C */
    s8   part_idx;            /* 0x6E index from the 'Part' chunk */
} O3dPart;

/* One draw packet inside an 'ExpF' chunk, 0x7F0 bytes: 5 GIF qwords built by o3d_expf_build_packets, then the vertex data. */
typedef struct O3dPacket {
    u64 giftag_ad;            /* 0x00 O3D_GIFTAG_AD4 */
    u64 giftag_ad_regs;       /* 0x08 O3D_GIFREGS_AD */
    u64 tex0;                 /* 0x10 before building: u32 key at 0x10 (record in the bank) and u32 bank handle at 0x20 */
    u64 tex0_reg;             /* 0x18 6 (TEX0_1) or 7 (TEX0_2) */
    u64 miptbp1;              /* 0x20 */
    u64 miptbp1_reg;          /* 0x28 0x34 (MIPTBP1_1) */
    u64 prmode;               /* 0x30 TME bit 4 | ABE bit 6 (record flag) | CTXT bit 9 (context 2) */
    u64 prmode_reg;           /* 0x38 0x1B */
    u64 clamp;                /* 0x40 */
    u64 clamp_reg;            /* 0x48 8 (CLAMP_1) or 9 (CLAMP_2) */
    u64 giftag_verts;         /* 0x50 O3D_GIFTAG_VERTS */
    u64 giftag_verts_regs;    /* 0x58 O3D_GIFREGS_VERTS */
    u8  vertex_data[O3D_PACKET_BYTES - 0x60]; /* 0x60 */
} O3dPacket;                  /* 0x7F0 */

/* The 'ExpF' chunk. */
typedef struct O3dExpf {
    u32 tag;                  /* 0x00 */
    u32 size;                 /* 0x04 */
    s32 count;                /* 0x08 number of packets */
    u32 alpha_mask;           /* 0x0C bit per packet (first packet = highest used bit): 1 = alpha blended (ABE) */
    O3dPacket packets[];      /* 0x10 */
} O3dExpf;

#define O3D_ASSERT_OFFSET(type, field, off) \
    _Static_assert(__builtin_offsetof(type, field) == (off), #type "." #field " is not at " #off)

_Static_assert(sizeof(void *) == 4, "o3d structures assume 32-bit pointers");
O3D_ASSERT_OFFSET(O3dPart, next, 0x08);
O3D_ASSERT_OFFSET(O3dPart, data, 0x0C);
O3D_ASSERT_OFFSET(O3dPart, trees, 0x10);
O3D_ASSERT_OFFSET(O3dPart, trees2, 0x20);
O3D_ASSERT_OFFSET(O3dPart, expf, 0x68);
O3D_ASSERT_OFFSET(O3dPart, part_idx, 0x6E);
_Static_assert(sizeof(O3dPacket) == 0x7F0, "O3dPacket size");
O3D_ASSERT_OFFSET(O3dPacket, tex0, 0x10);
O3D_ASSERT_OFFSET(O3dPacket, miptbp1, 0x20);
O3D_ASSERT_OFFSET(O3dPacket, prmode, 0x30);
O3D_ASSERT_OFFSET(O3dPacket, clamp, 0x40);
O3D_ASSERT_OFFSET(O3dPacket, giftag_verts, 0x50);
O3D_ASSERT_OFFSET(O3dExpf, count, 0x08);
O3D_ASSERT_OFFSET(O3dExpf, alpha_mask, 0x0C);
O3D_ASSERT_OFFSET(O3dExpf, packets, 0x10);

#endif /* READABLE_O3D_H */
