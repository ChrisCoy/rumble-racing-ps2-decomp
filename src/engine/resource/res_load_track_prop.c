/* @orig func_001AE570 0x001AE570 */
#include "ps2types.h"

extern u8 *res_chunk_find(u8 *base, u32 size, u32 tag, u32 type);
extern struct Node *res_find(s32 tag, s32 id);
extern u8 *res_chunk_data(u8 *base, u32 size, u32 tag, u32 type);
extern void prop_spawn(void *tact_data, u32 o3d_model, void *other_res);
extern void heap_free(void *ctx);

extern u8 D_001F21BF;

/**
 * Resource loader for track props (called by RR_HandleCact): parses 'aRSL' and
 * 'tACT' chunks, resolves the referenced model via res_find, spawns the prop
 * via prop_spawn (skipping split-screen-hidden props when D_001F21BF != 0),
 * and frees `ctx`.
 *
 * @orig func_001AE570
 */
void res_load_track_prop(void *ctx)
{
    u8 **pCtx = (u8 **)ctx;
    u8 *base = *pCtx;
    u32 size = (u32)pCtx[9];
    u32 type = (u32)pCtx[8];
    u8 *arsl;
    u8 *tact;
    u32 *node;

    arsl = res_chunk_find(base, size, 0x6152534C, type); /* 'aRSL' */
    *(u32 *)(arsl + 8) = (*(u32 *)(arsl + 4) - 0xC) >> 3;
    node = (u32 *)res_find(*(s32 *)(arsl + 0xC), *(s32 *)(arsl + 0x10));

    tact = res_chunk_data(*pCtx, (u32)pCtx[9], 0x74414354, (u32)pCtx[8]); /* 'tACT' */
    if (D_001F21BF == 0 || (tact[0x28] & 2) == 0) {
        if (*(u32 *)(arsl + 0xC) == 0x6F336420) { /* 'o3d ' */
            prop_spawn(tact - 4, *node, NULL);
        } else {
            prop_spawn(tact - 4, 0, (void *)*node);
        }
    }
    heap_free(ctx);
}
