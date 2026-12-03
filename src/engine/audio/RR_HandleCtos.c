/* @orig func_00125A10 0x00125A10 */
#include "ps2types.h"
#include "engine/resource/res.h"

extern void res_list_append(ResNode *node); /* func_00127B10 */
extern u8 *res_chunk_data(u8 *base, u32 size, u32 id, u32 type); /* func_00127D30 */

typedef struct {
    s16 first_idx;
    s16 count;
    s16 flag;
    s16 pad;
    s32 value;
} CtosBucket; /* size: 12 (0xC) bytes */

typedef struct {
    s32 field_0;
    s32 scaled_val;
    s32 bucket_idx;
} CtosEntry; /* size: 12 (0xC) bytes */

typedef struct {
    s32 count;
    CtosEntry entries[];
} CtosData;

typedef struct {
    u8 pad[0x2C];
    CtosData *data;
} StreamSlot;

extern s32 D_001EF9DC;            /* -0x1d14($gp): active stream slot index */
extern StreamSlot D_001EF9E0[];   /* -0x1d10($gp): stride 0xD8 stream slots */
extern CtosBucket D_001EFDC0[77]; /* -0x1930($gp): 0x4D = 77 buckets */

/**
 * RR_HandleCtos - keep a 'Ctos' resource node, locate its 'tTOS' sub-chunk, and build the 77-bucket index.
 *
 * Called by res_dispatch_chunks for RES_TAG_CTOS. Stores the 'tTOS' payload in the active
 * stream slot (D_001EF9E0[D_001EF9DC]), back-links the ResNode pointer at data[-1], resets
 * all 77 buckets in D_001EFDC0, divides each entry's scaled_val by 0x6000, and indexes
 * entries into their corresponding buckets.
 * @orig func_00125A10
 */
void RR_HandleCtos(ResNode *node)
{
    s32 index;
    StreamSlot *slot;
    CtosData *data;
    s32 i;

    index = D_001EF9DC;
    slot = (StreamSlot *)((u8 *)D_001EF9E0 + index * 0xD8);

    res_list_append(node);

    data = (CtosData *)res_chunk_data((u8 *)node->data, node->param2, RES_SUB_TTOS, node->param);
    slot->data = data;

    /* Store the owning ResNode pointer immediately preceding the 'tTOS' payload */
    ((ResNode **)data)[-1] = node;

    for (i = 0; i < 77; i++) {
        D_001EFDC0[i].first_idx = 0;
        D_001EFDC0[i].count = 0;
        D_001EFDC0[i].flag = -1;
        D_001EFDC0[i].value = -10000;
    }

    for (i = 0; i < slot->data->count; i++) {
        CtosEntry *entry = &slot->data->entries[i];
        entry->scaled_val /= 0x6000;
        if (entry->bucket_idx >= 0 && entry->bucket_idx < 77) {
            CtosBucket *bucket = &D_001EFDC0[entry->bucket_idx];
            if (bucket->count == 0) {
                bucket->first_idx = (s16)i;
            }
            bucket->count++;
        }
    }
}
