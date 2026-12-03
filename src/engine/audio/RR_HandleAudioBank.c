/* @orig func_001ABB80 0x001ABB80 */
#include "ps2types.h"
#include "engine/resource/res.h"

void RR_HandleAudioBank(ResNode *node);

extern void heap_free(void *node); /* func_00121230 */
extern ResNode *audio_bank_wrap_subchunk(void *base, s32 size, u32 tag, u8 slot_id, s32 alloc_mode); /* func_001ABAE0 */
extern u8 audio_engine_slot_alloc(s32 arg1, u32 tag, u32 size); /* func_001ACBD0 */
extern s32 audio_iop_submit(u8 kind, u32 node_addr, u32 aligned_size, s32 a3); /* func_001B6290 */

#define AUDIO_ENABLED   (*(s32 *)(ps2_gp + 0x1ACC))
#define AUDIO_BUSY_FLAG (GP8(0x1F51))

/**
 * RR_HandleAudioBank - handle 'Ceng', 'Cshd', 'Cvkb', and 'Cvkh' audio bank resource nodes.
 *
 * Called by res_dispatch_chunks for audio bank tags (and recursively for sub-banks).
 * - 'Ceng' (engine sound pack, header_id == 2 && version == 1): allocates an engine slot,
 *   wraps its embedded 'Cvkh' and 'Cvkb' slices into 64-byte-aligned ResNodes via
 *   audio_bank_wrap_subchunk, and dispatches both recursively.
 * - 'Cshd' (header_id == 7), 'Cvkb', 'Cvkh': submits the 64-byte-aligned node to the IOP
 *   audio command queue (func_001B6290, kinds 2/1/0). Frees the node when not retained.
 * @orig func_001ABB80
 */
void RR_HandleAudioBank(ResNode *node)
{
    s32 should_free = 1;

    if (AUDIO_ENABLED != 0) {
        u8 *node_bytes = (u8 *)node;
        u8 *data = (u8 *)node->data;
        u32 payload_size = node->param2;
        u32 aligned_size = (u32)(data - node_bytes) + payload_size;
        u32 remainder = aligned_size & 0x3F;
        if (remainder != 0) {
            aligned_size += (0x40 - remainder);
        }

        u32 tag = node->tag;
        if (tag == RES_TAG_CENG) {
            u16 header_id = *(u16 *)data;
            if (header_id == 2 && data[2] == 1) {
                while (AUDIO_BUSY_FLAG == 1) {
                    /* busy wait */
                }
                s32 bank1_offset = *(s32 *)(data + 8);
                u8 slot_id = audio_engine_slot_alloc(1, RES_TAG_CENG, aligned_size);
                s32 bank1_size = *(s32 *)(data + 0xC);
                s32 bank2_size = *(s32 *)(data + 0x10);

                ResNode *bank1 = audio_bank_wrap_subchunk(data + bank1_offset, bank1_size, RES_TAG_CVKH, slot_id, 1);
                if (bank1 != NULL) {
                    ResNode *bank2 = audio_bank_wrap_subchunk(data + bank1_offset + bank1_size, bank2_size, RES_TAG_CVKB, slot_id, 1);
                    if (bank2 == NULL) {
                        heap_free(bank1);
                    } else {
                        RR_HandleAudioBank(bank1);
                        RR_HandleAudioBank(bank2);
                    }
                }
            }
        } else if (tag == RES_TAG_CSHD) {
            u16 header_id = *(u16 *)data;
            if (header_id == 7) {
                should_free = audio_iop_submit(2, (u32)node, aligned_size, 0);
            }
        } else if (tag == RES_TAG_CVKB) {
            should_free = audio_iop_submit(1, (u32)node, aligned_size, 0);
        } else if (tag == RES_TAG_CVKH) {
            should_free = audio_iop_submit(0, (u32)node, aligned_size, 0);
        }
    }

    if (should_free != 0) {
        heap_free(node);
    }
}
