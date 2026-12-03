#ifndef READABLE_RES_H
#define READABLE_RES_H
/*
 * Resource chunks: every loaded file chunk is a node (ResNode) that res_dispatch_chunks unlinks from the pending list and hands
 * to the handler of its 4CC tag (RR_Handle*). Handlers either consume the node (and heap_free it) or keep it: they store a
 * release function in `handler` and queue the node with res_list_append (o3d / o3da / obf / Ctos / Cfun / Csac).
 * TYPES ONLY (headers are not alias-mapped, see include/engine/graphics/text.h).
 */
#include "ps2types.h"

#define RES_FOURCC(a, b, c, d) (((u32)(a) << 24) | ((u32)(b) << 16) | ((u32)(c) << 8) | (u32)(d))

#define RES_TAG_ICO   RES_FOURCC('i', 'c', 'o', ' ')
#define RES_TAG_TXTR  RES_FOURCC('T', 'x', 't', 'R')
#define RES_TAG_RLED  RES_FOURCC('R', 'l', 'e', 'D')
#define RES_TAG_MCIC  RES_FOURCC('M', 'c', 'I', 'c')
#define RES_TAG_GIMG  RES_FOURCC('G', 'i', 'm', 'g')
#define RES_TAG_CARI  RES_FOURCC('C', 'a', 'r', 'I')
#define RES_TAG_CIMG  RES_FOURCC('C', 'i', 'm', 'g')
#define RES_TAG_TIMG  RES_FOURCC('T', 'i', 'm', 'g')
#define RES_TAG_LIMG  RES_FOURCC('L', 'i', 'm', 'g')
#define RES_TAG_MASK  RES_FOURCC('M', 'a', 's', 'k')
#define RES_TAG_BIMG  RES_FOURCC('B', 'i', 'm', 'g')
#define RES_TAG_TXF2  RES_FOURCC('t', 'x', 'f', '2')
#define RES_TAG_CVKB  RES_FOURCC('C', 'v', 'k', 'b')
#define RES_TAG_CVKH  RES_FOURCC('C', 'v', 'k', 'h')
#define RES_TAG_CSHD  RES_FOURCC('C', 's', 'h', 'd')
#define RES_TAG_CENG  RES_FOURCC('C', 'e', 'n', 'g')
#define RES_TAG_CNET  RES_FOURCC('C', 'n', 'e', 't')
#define RES_TAG_SFN   RES_FOURCC('s', 'f', 'n', ' ')
#define RES_TAG_GMD   RES_FOURCC('g', 'm', 'd', ' ')
#define RES_TAG_OBF   RES_FOURCC('o', 'b', 'f', ' ')
#define RES_TAG_TXF   RES_FOURCC('t', 'x', 'f', ' ')
#define RES_TAG_CTOS  RES_FOURCC('C', 't', 'o', 's')
#define RES_TAG_CFUN  RES_FOURCC('C', 'f', 'u', 'n')
#define RES_TAG_CSAC  RES_FOURCC('C', 's', 'a', 'c')
#define RES_TAG_RPNS  RES_FOURCC('R', 'P', 'N', 'S')
#define RES_TAG_CACT  RES_FOURCC('C', 'a', 'c', 't')
#define RES_TAG_O3DA  RES_FOURCC('o', '3', 'd', 'a')
#define RES_TAG_O3D   RES_FOURCC('o', '3', 'd', ' ')
#define RES_TAG_CCTR  RES_FOURCC('C', 'c', 't', 'r')
#define RES_TAG_RLST  RES_FOURCC('R', 'L', 's', 't')
#define RES_TAG_RSCE  RES_FOURCC('r', 's', 'c', 'E')
#define RES_TAG_RSCB  RES_FOURCC('r', 's', 'c', 'B')

/* Sub-chunk ids inside a node's data (res_chunk_data / res_chunk_find walk them): the handlers of Ctos, Cfun, Csac, Cact. */
#define RES_SUB_TTOS  RES_FOURCC('t', 'T', 'O', 'S')
#define RES_SUB_TFUN  RES_FOURCC('t', 'F', 'U', 'N')
#define RES_SUB_TEXT  RES_FOURCC('t', 'E', 'X', 'T')
#define RES_SUB_TSAC  RES_FOURCC('t', 'S', 'A', 'C')
#define RES_SUB_TACT  RES_FOURCC('t', 'A', 'C', 'T')
#define RES_SUB_ARSL  RES_FOURCC('a', 'R', 'S', 'L')

/* A loaded chunk. Words 0..2 belong to the handler (data pointer, previous data pointer, release function). */
typedef struct ResNode {
    u32 data;                 /* 0x00 */
    u32 data2;                /* 0x04 */
    void (*handler)(void *);  /* 0x08 release function a handler installs (o3d_release ...) */
    struct ResNode *next;     /* 0x0C list links (pending list, res_list_append list) */
    struct ResNode *prev;     /* 0x10 */
    u8   _unk_14[8];          /* 0x14 */
    u32  tag;                 /* 0x1C 4CC tag, see RES_TAG_* */
    u32  param;               /* 0x20 tag specific (for txf: slot; txf >= 10000 = ...) */
    u32  param2;              /* 0x24 tag specific (for o3d: byte length) */
    u32  reloc[3];            /* 0x28 three addresses the dispatcher moves by the load offset (gp+0xAE4) */
} ResNode;                    /* 0x34 */

/* One slot of the texture table g_tex_table (D_001EAC04 holds a pointer to a pointer to the slot array). */
typedef struct TexSlot {
    u32 bank;                 /* 0x00 texture bank handle (tex_bank_load result), stored by RR_HandleTxf at slot node->param */
    u32 base;                 /* 0x04 first bank index of the slot's set; added to a texture reference by obf_parse_node */
} TexSlot;                    /* 8 */

#define RES_ASSERT_OFFSET(type, field, off) \
    _Static_assert(__builtin_offsetof(type, field) == (off), #type "." #field " is not at " #off)

_Static_assert(sizeof(void *) == 4, "ResNode assumes 32-bit pointers");
RES_ASSERT_OFFSET(ResNode, handler, 0x08);
RES_ASSERT_OFFSET(ResNode, next, 0x0C);
RES_ASSERT_OFFSET(ResNode, prev, 0x10);
RES_ASSERT_OFFSET(ResNode, tag, 0x1C);
RES_ASSERT_OFFSET(ResNode, param, 0x20);
RES_ASSERT_OFFSET(ResNode, param2, 0x24);
RES_ASSERT_OFFSET(ResNode, reloc, 0x28);

#endif /* READABLE_RES_H */
