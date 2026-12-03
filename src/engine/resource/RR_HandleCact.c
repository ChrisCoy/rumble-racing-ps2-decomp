/* @orig func_0016C3A0 0x0016C3A0 */
#include "ps2types.h"
#include "engine/resource/res.h"

extern ResNode *res_find(s32 tag, s32 param); /* func_00127BD0 */
extern u8 *res_chunk_data(u32 base, u32 size, u32 id, u32 type); /* func_00127D30 */
extern void heap_free(ResNode *node); /* func_00121230 */
extern u8 *res_chunk_find(u32 base, u32 size, u32 id, u32 type); /* func_00127DC0 */
extern void res_load_tact_emitter(ResNode *node); /* func_0012F530 */
extern void res_load_actc_emitter(ResNode *node); /* func_0012F6D0 */
extern void cam_zone_load_from_cact(ResNode *node); /* func_0015D7B0 */
extern s32 actor_create_id(void *init_args); /* func_0016C1F0 */
extern s32 actor_class_handler(u8 class_id); /* func_0016C6E0 */
extern void race_init_start_marker(ResNode *node); /* func_0017B9F0 */
extern void res_load_track_prop(ResNode *node); /* func_001AE570 */

extern u8 D_001F21BF;

/**
 * RR_HandleCact - spawn an actor from a 'Cact' resource node.
 *
 * Called by res_dispatch_chunks for RES_TAG_CACT. Reads the 'tACT' sub-chunk class byte at +4:
 * special classes ('g', 'f', '`', 'U', 'T') delegate directly to dedicated spawners; all other
 * classes resolve their 'aRSL' reference table via res_find, invoke func_0016C1F0 with the
 * actor_class_handler callback, and heap_free the node.
 * @orig func_0016C3A0
 */
void RR_HandleCact(ResNode *node) {
    u8 *tact;
    u8 class_id;
    /* Keep the original 0x70 frame and real jal calls (no GCC sibcalls): callees such as 0012F6D0 copy a partly
     * uninitialised stack struct into the actor, so they must run at the original stack depth to see the same
     * leftovers (left by res_chunk_data) as the original game. */
    volatile u8 frame_pad[0x30];

    frame_pad[0] = 0;
    tact = res_chunk_data(node->data, node->param2, RES_SUB_TACT, node->param) - 4;
    class_id = tact[4];

    if (class_id == 'g') {
        res_load_actc_emitter(node);
    } else if (class_id == 'f') {
        res_load_tact_emitter(node);
    } else if (class_id == '`') {
        res_load_track_prop(node);
    } else if (class_id == 'U') {
        race_init_start_marker(node);
    } else if (class_id == 'T') {
        cam_zone_load_from_cact(node);
    } else {
        if (D_001F21BF == 0 || (*(u32 *)(tact + 0x14) & 0x100) == 0) {
            u8 *arsl;
            u32 *table;
            u32 count;
            u32 i;
            struct {
                s32 callback;   /* +0x00 (0x60($sp)) */
                u32 *table;     /* +0x04 (0x64($sp)) */
                u8 *tact;       /* +0x08 (0x68($sp)) */
                ResNode *node;  /* +0x0C (0x6C($sp)) */
            } init_args;

            arsl = res_chunk_find(node->data, node->param2, RES_SUB_ARSL, node->param);
            table = (u32 *)(arsl + 8);
            count = (*(u32 *)(arsl + 4) - 0xC) >> 3;
            table[0] = count;

            for (i = 0; i < count; i++) {
                if (table[2 * i + 2] != 0) {
                    table[2 * i + 2] = (u32)res_find((s32)table[2 * i + 1], (s32)table[2 * i + 2]);
                }
            }

            init_args.callback = actor_class_handler(tact[4]);
            init_args.table = table;
            init_args.tact = tact;
            init_args.node = node;

            node->data = (u32)table;
            node->handler = NULL;
            node->data2 = (u32)actor_create_id(&init_args);
        }
        heap_free(node);
    }
}
