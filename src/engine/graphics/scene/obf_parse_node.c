/* @orig func_0012C970 0x0012C970 */
#include "ps2types.h"
#include "engine/graphics/obf.h"

extern void obf_cache_init(void *buffer);
extern void obf_parse_noop(void); /* empty stub, called once after the item loop */
extern u32  tex_bank_find_by_id(u32 a0, u32 a1); /* index of the record with key a1 in the bank a0, 0x80000000 if missing */
extern void tex_table_select(u32 value);      /* select the resource table (D_001EAC04) */
extern u32  tex_table_current(void);           /* the current resource table */
extern u32  tex_bank_get(u32 value);      /* value of entry [value] of the current table */
extern u32  tex_slot_base(u32 value);      /* second word of entry [value] */

/**
 * obf_parse_node - build one node of an 'Obf ' tree from the chunk stream and recurse into its children.
 *
 * stream_a walks the chunk: [8 bytes][ObfHeader 0x60][8 bytes + item offsets][8 bytes + item block]; stream_b hands out the
 * child pointer tables (one pointer per child, written back to front). Nodes are 64 bytes (ObfNode) and the children of a node
 * follow it directly in memory; the function returns how many nodes it built, itself included.
 *
 * For every item (texture reference != -1) it resolves the reference through the resource table `res_table` into a texture bank,
 * finds the record in the bank and packs the GS registers the draw needs:
 *   TEX0_x   = TBP0 | TBW << 14 | PSM << 20 | TW << 26 | TH << 30 | TCC = 1 << 34 | CBP << 37 | CPSM << 51 | CLD = 1 << 61
 *   MIPTBP1_x = TBP1 | TBW1 << 14 | TBP2 << 20 | TBW2 << 34 | TBP3 << 40 | TBW3 << 54
 *   CLAMP_x  = WMS (bit 0 of the record flags) | WMT (bit 1) << 2
 * and chooses context 1 or 2 by the record's context byte (+0x31): register ids 6/7, 8/9. A hook at gp-0x7C38 may supply the
 * values instead (then the bank record is not read). Item words: 0..1 TEX0, 2 reg id, 4..5 MIPTBP1, 8 PRMODE low (0x10 TME, 0x200 CTXT = context 2),
 * 12..13 CLAMP, 14 reg id.
 * `node` is an ObfNode (include/readable/obf.h) accessed as 16 words on purpose: a typed overlay lets GCC drop reloads of *stream_a and
 * reshuffles the registers of this -Os function (tried with readable_try.py, the object differs). The word comments name the fields.
 * @orig func_0012C970
 */
s32 obf_parse_node(u32 *node, u32 res_table, u32 **stream_a, u32 **stream_b) {
    u8 cache[0x450];
    u64 tex0;
    u64 miptbp1;
    u64 clamp;
    s32 ctx_select;
    s32 total_nodes;
    u8 *header;
    s32 *index_ptr;
    u32 *child_node;
    s32 count;
    s32 i;

    total_nodes = 1;

    *stream_a += 2;
    header = (u8 *)*stream_a;
    *stream_a = (u32 *)(header + 0x60);
    node[4] = (u32)header;                         /* ObfNode.header */

    ((f32 *)node)[0] = *(f32 *)(header + 0x48);
    ((f32 *)node)[1] = *(f32 *)(header + 0x4C);
    ((f32 *)node)[2] = *(f32 *)(header + 0x50);
    ((f32 *)node)[3] = *(f32 *)(header + 0x54);

    {
        u8 *pre = (u8 *)*stream_a;
        *stream_a += 2;
        index_ptr = (s32 *)*stream_a;
        node[5] = (u32)index_ptr;                  /* ObfNode.item_offsets */
        *stream_a = (u32 *)((u8 *)*stream_a + *(s32 *)(pre + 4));
    }
    *stream_a += 2;
    node[10] = (u32)*stream_a;                     /* ObfNode.items */
    *stream_a = (u32 *)((u8 *)*stream_a + (*(s32 *)(header + 4) * 4));

    if (*(s16 *)(header + 2) != 0) {
        obf_cache_init(cache);

        for (i = 0; i < *(s16 *)(header + 2); i++, index_ptr++) {
            u32 *w = (u32 *)(node[10] + *index_ptr * 4);

            if ((s32)w[4] != -1) {
                u32 saved_table = tex_table_current();
                tex_table_select(res_table);

                u32 base_index = tex_slot_base(w[4]);
                u32 texture_ref = w[4];
                u32 key = w[0];
                u32 bank = tex_bank_get(texture_ref + base_index);

                tex_table_select(saved_table);

                u32 rec_index = tex_bank_find_by_id(bank, key);
                u8 *rec = (u8 *)(*(u32 *)(bank + 0xC) + rec_index * 0x48);

                u8 hook_result = 0;
                u32 hook = *(u32 *)GP32(-0x7C38);
                if (hook != 0) {
                    typedef u8 (*ObfItemHook)(u32 *, u32, u32, s32 *, u64 *, u64 *, u64 *);
                    hook_result = ((ObfItemHook)hook)(node, texture_ref + base_index, key, &ctx_select, &tex0, &miptbp1, &clamp);
                }

                if (hook_result == 0) {
                    u8 *pal = (u8 *)(*(u32 *)(bank + 0x10) + *(s8 *)(rec + 0x44) * 12);

                    /* lh/lb are sign-extended before the 64-bit shifts (dsll/dsll32) */
                    tex0 = (u64)(s64)*(s16 *)(rec + 8)
                            | ((u64)(s64)*(s16 *)(rec + 0xA) << 14)
                            | ((u64)(s64)*(s8 *)(rec + 0x30) << 20)
                            | ((u64)(s64)*(s8 *)(rec + 0x42) << 26)
                            | ((u64)(s64)*(s8 *)(rec + 0x43) << 30)
                            | ((u64)4 << 32)
                            | ((u64)(s64)*(s16 *)(pal + 6) << 37)
                            | ((u64)(s64)*(s16 *)(pal + 0xA) << 51)
                            | ((u64)0x20000000 << 32);   /* lui 0x2000; dsll32 */

                    miptbp1 = (u64)(s64)*(s16 *)(rec + 0x14)
                            | ((u64)(s64)*(s16 *)(rec + 0x16) << 14)
                            | ((u64)(s64)*(s16 *)(rec + 0x20) << 20)
                            | ((u64)(s64)*(s16 *)(rec + 0x22) << 34)
                            | ((u64)(s64)*(s16 *)(rec + 0x2C) << 40)
                            | ((u64)(s64)*(s16 *)(rec + 0x2E) << 54);

                    clamp = (u64)((*(u8 *)(rec + 0x47) & 1) ? 1 : 0)
                            | ((u64)((*(u8 *)(rec + 0x47) & 2) ? 1 : 0) << 2);

                    ctx_select = *(s8 *)(rec + 0x31);
                }

                w[0] = (u32)tex0;
                w[1] = (u32)(tex0 >> 32);
                w[2] = (ctx_select == 1) ? 7 : 6;
                w[3] = 0;
                w[4] = (u32)miptbp1;
                w[5] = (u32)(miptbp1 >> 32);

                if (ctx_select == 1) {
                    w[8] |= 0x200;                      /* PRMODE.CTXT: context 2 */
                } else {
                    w[8] &= ~0x200;
                }

                w[12] = (u32)clamp;
                w[13] = (u32)(clamp >> 32);
                w[14] = (ctx_select == 1) ? 9 : 8;
                w[15] = 0;
            }
        }

        obf_parse_noop();
    }

    node[6] = 0;                                   /* ObfNode.children */
    count = *(s16 *)header;
    if (count != 0) {
        child_node = node + 16;
        node[6] = (u32)*stream_b;
        *stream_b += count;

        for (i = 0; i < count; i++) {
            ((u32 **)node[6])[count - 1 - i] = child_node;

            if (i == 0) {
                child_node[9] = 0;                 /* next_sibling */
            } else {
                child_node[9] = node[8];           /* next_sibling = the previously linked child */
            }

            node[8] = (u32)child_node;             /* last_child */
            child_node[7] = (u32)node;             /* parent */

            s32 sub_nodes = obf_parse_node(child_node, res_table, stream_a, stream_b);
            child_node += sub_nodes * 16;
            total_nodes += sub_nodes;
        }
    }

    return total_nodes;
}
