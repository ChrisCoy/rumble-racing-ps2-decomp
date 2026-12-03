/* @orig func_0016A2A0 0x0016A2A0 */
#include "ps2types.h"

/* Forward declarations */
void RR_HandleO3da(void *param_1);
extern void res_list_append(void *node); /* func_00127B10 */
extern u32 o3d_parse_chunks(u8 *data, s32 size, u32 id); /* func_00169E00 */
extern void o3d_release(void); /* func_0016A030 */

typedef struct O3daEntry {
    s32 size;       /* offset 0x10 */
    u32 result;     /* offset 0x14 */
} O3daEntry;

typedef struct O3daHeader {
    u8 *data_offset; /* offset 0x00: relative offset to data */
    s32 data_start;  /* offset 0x04 */
    u32 count;       /* offset 0x08 */
} O3daHeader;

typedef struct O3daContext {
    O3daHeader *header;    /* offset 0x00 */
    u32 field_04;          /* offset 0x04 */
    void (*handler)(void); /* offset 0x08 */
    u8 pad[0x14];          /* offset 0x0c - 0x1f */
    u32 multiplier_base;   /* offset 0x20 */
} O3daContext;

/**
 * RR_HandleO3da - Process O3DA resource entries, invoke func_00169E00 on each,
 * update handler callbacks, and queue the node into the list.
 */
void RR_HandleO3da(void *param_1)
{
    O3daContext *ctx = (O3daContext *)param_1;
    O3daHeader *header = ctx->header;
    u8 *cur_data = (u8 *)header + header->data_start;
    O3daEntry *entry = (O3daEntry *)((u8 *)header + 0x10);   /* lw s3,0x10(s4) / sw v0,0x14(s4), stride 8 */
    u32 i;
    u32 mult = ctx->multiplier_base;
    u32 base_id = mult * 100000;   /* ctx[0x20] * 100000 */

    for (i = 0; i < header->count; i++) {
        s32 size = entry->size;
        entry->result = o3d_parse_chunks(cur_data, size, i + base_id);
        cur_data += size;
        entry++;
    }

    ctx->field_04 = 0;
    ctx->handler = o3d_release;
    res_list_append(ctx);
}
