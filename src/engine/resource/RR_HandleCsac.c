/* @orig func_00127550 0x00127550 */
#include "ps2types.h"
#include "engine/resource/res.h"

typedef struct CsacNode {
    ResNode res;        /* 0x00..0x33 */
    u32 offset_34;      /* 0x34 */
} CsacNode;

typedef struct CsacContext {
    u8 pad_00[0x0C];
    s32 period;         /* 0x0C */
    u32 timer;          /* 0x10 */
    u8 pad_14[0x06];
    u16 state_flags;    /* 0x1A */
    void *data_start;   /* 0x1C */
    void *data_end;     /* 0x20 */
    void *class_fn;     /* 0x24 */
    void *res_table;    /* 0x28 */
    u8 *act_data;       /* 0x2C */
    void *owner_node;   /* 0x30 */
} CsacContext;

typedef struct CsacRefEntry {
    s32 tag;
    s32 param_or_node;
} CsacRefEntry;

typedef struct CsacRefTable {
    u32 count;
    CsacRefEntry entries[1];
} CsacRefTable;

typedef struct CsacActiveList {
    s32 count;
    void *items[1];
} CsacActiveList;

extern void res_list_append(ResNode *node); /* func_00127B10 */
extern ResNode *res_find(s32 tag, s32 param); /* func_00127BD0 */
extern u8 *res_chunk_data(u8 *base, u32 size, u32 id, u32 type); /* func_00127D30 */
extern void heap_free(void *node); /* func_00121230 */
extern u8 *res_chunk_find(u8 *base, u32 size, u32 id, u32 type); /* func_00127DC0 */
extern u32 math_rand_next_b(void); /* func_00127E70 */
extern void *actor_class_handler(u8 class_id); /* func_0016C6E0 */

extern u8 D_001F21BF;
extern CsacActiveList *D_001F0188;

/**
 * RR_HandleCsac - register a 'Csac' (scheduled actor) resource node and resolve its 'aRSL' references.
 *
 * Called by res_dispatch_chunks for RES_TAG_CSAC. Locates 'tSAC', 'tACT', and 'aRSL' sub-chunks;
 * drops the node if D_001F21BF is set and bit 0x100 of act_data+0x14 is set. Otherwise keeps the
 * node, appends it to D_001F0188, scales the timer period by 20, resolves each non-zero 'aRSL'
 * reference with res_find, and binds actor_class_handler(act_data[4]).
 * @orig func_00127550
 */
void RR_HandleCsac(CsacNode *node) {
    CsacContext *ctx;
    u8 *act;
    u8 *rsl;
    CsacRefTable *table;
    u32 i;

    ctx = (CsacContext *)res_chunk_find((u8 *)node->res.data, node->res.param2, RES_SUB_TSAC, node->res.param);
    act = res_chunk_data((u8 *)node->res.data, node->res.param2, RES_SUB_TACT, node->res.param);
    ctx->act_data = act - 4;

    if (D_001F21BF != 0 && (*(u32 *)(ctx->act_data + 0x14) & 0x100) != 0) {
        heap_free(node);
        return;
    }

    res_list_append(&node->res);
    D_001F0188->items[D_001F0188->count++] = node;

    node->res.data2 = (u32)ctx;
    node->res.handler = NULL;
    ctx->state_flags = 0;

    ctx->period *= 20;
    if (ctx->period < 0) {
        ctx->period = -ctx->period;
        ctx->timer = ctx->period;
    } else {
        ctx->timer = math_rand_next_b() % ctx->period;
    }

    ctx->data_start = (u8 *)node + 0x3C;
    ctx->data_end = (u8 *)ctx->data_start + node->offset_34;

    rsl = res_chunk_find((u8 *)node->res.data, node->res.param2, RES_SUB_ARSL, node->res.param);
    table = (CsacRefTable *)(rsl + 8);
    ctx->res_table = table;
    table->count = (*(u32 *)(rsl + 4) - 0xC) >> 3;

    for (i = 0; i < table->count; i++) {
        if (table->entries[i].param_or_node != 0) {
            table->entries[i].param_or_node = (s32)res_find(table->entries[i].tag, table->entries[i].param_or_node);
        }
    }

    ctx->class_fn = actor_class_handler(*(u8 *)(ctx->act_data + 4));
    ctx->owner_node = node;
}
