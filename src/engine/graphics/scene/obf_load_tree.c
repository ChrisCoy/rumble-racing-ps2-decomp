/* @orig obf_load_tree 0x0012C860 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern void *heap_alloc(u32 size, u32 align, u32 flags);
extern void *tex_table_current(void); /* func_00164360 */
extern void obf_parse_node(void *node, void *context, void **p_in, void **p_out);

/**
 * obf_load_tree - build the node tree of an 'Obf ' chunk.
 *
 * chunk      the chunk in memory: +0x10 s16 = number of nodes, the node streams start at +0x18
 * res_table  resource table used to resolve texture references; 0 = the table that is current now
 * Allocates one block (ObfTree head 16 bytes + count * 64 node bytes + (count - 1) * 4 bytes of child pointer tables, so
 * count * 68 + 12) and lets obf_parse_node fill it. Returns the block (free it with obf_free_tree).
 * Callers: func_0012C830 (RR_HandleObf), func_00169E00.
 * @orig obf_load_tree
 */
void *obf_load_tree(void *chunk, void *res_table)
{
    u8 *base = (u8 *)chunk;
    s16 count = *(s16 *)(base + 0x10);
    struct { u8 pad[0x38]; void *in; void *out; } __attribute__((aligned(16))) frame;  /* original frame 0x50: in @+0x48, out @+0x4C */
#define io frame   /* original: in @sp+0x48, out @sp+0x4C (adjacent) */
    void *allocated;
    void **obj;

    /*
     * Size calculation:
     * v0 = count << 6 (count * 64)
     * v1 = v0 + 16
     * (count - 1) * 4
     * size = (count * 64) + 16 + (count - 1) * 4 = count * 68 + 12
     */
    io.in = base + 0x18;
    u32 alloc_size = (count << 6) + 0x10 + ((count - 1) << 2);
    allocated = heap_alloc(alloc_size, 2, 0x10);

    obj = (void **)allocated;
    obj[2] = (void *)0;
    obj[0] = chunk;
    obj[1] = base + 0x10;

    io.out = (void *)((u8 *)allocated + 0x10);
    obj[3] = io.out;

    /* io.out += (*(s16 *)obj[1]) << 6 */
    io.out = (void *)((u8 *)io.out + (*(s16 *)obj[1] << 6));

    if (res_table == NULL) {
        res_table = tex_table_current();
    }

    obf_parse_node(obj[3] /* asm: lw a0,0xc(s0), s0 = allocated */, res_table, &io.in, &io.out);

    return allocated;
}
