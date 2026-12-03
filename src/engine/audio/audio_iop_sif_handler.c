/* @orig func_001ABD80 0x001ABD80 */
#include "ps2types.h"

/* Forward declarations of callees */
extern void util_mem_copy(void *dst, const void *src, u32 size);
extern void heap_free(u32 arg0);
extern void stream_music_stop(void);
extern void stream_vagm_a_stop(void);
extern void stream_chunk_release_enqueue(u32 arg0);
extern void audio_iop_pump_queue(u32 arg0);
extern void audio_iop_send_ack(u32 arg0, u32 arg1);
extern void audio_iop_release_slot(u32 index);

/* Struct definition based on 0x40 byte structure */
typedef struct {
    u8 pad0[0x10];
    u32 field_10;
    u8 pad14[0x8];
    u8 field_1c;
    u8 field_1d;
    u8 field_1e;
    u8 field_1f;
    u8 pad20[0x20];
} TargetItem;

/* Global variables relative to gp */
#define D_001F4800 ((TargetItem *)(ps2_gp + 0x3110))
#define D_001F3641 GP8(0x1F51)
#define D_001F3680 (*(TargetItem *)(ps2_gp + 0x1F90))
#define D_001F369C GP8(0x1FAC)
#define D_001F36D8 GP32(0x1FE8)
#define D_001F31DC GP32(0x1AEC)

/*
 * Dispatches an event or message according to fields at 0x1c, 0x1d, etc.
 */
void audio_iop_sif_handler(TargetItem *item) {
    if (item->field_1c == 3) {
        TargetItem *target = &D_001F4800[item->field_1e];
        if (target->field_1c == 2) {
            u8 type = target->field_1d;
            if (type < 10) {
                switch (type) {
                    case 0:
                    case 1:
                    case 2:
                        heap_free(target->field_10);
                        audio_iop_release_slot(target->field_1e);
                        audio_iop_pump_queue(1);
                        return;
                    case 3:
                    case 4:
                    case 7:
                        stream_chunk_release_enqueue(target->field_10);
                        break;
                    case 5:
                        D_001F36D8 = 1;
                        break;
                    case 9:
                        D_001F3641 = 0;
                        break;
                    default:
                        break;
                }
            }
            audio_iop_release_slot(target->field_1e);
            audio_iop_pump_queue(1);
        }
    } else if (item->field_1c == 2) {
        if (item->field_1d == 6) {
            if (item->field_1f == 3) {
                stream_vagm_a_stop();
            } else if (item->field_1f == 1) {
                stream_music_stop();
            }
            audio_iop_send_ack(item->field_1e, 1);
        } else {
            if (D_001F369C == 0) {
                util_mem_copy(&D_001F3680, item, 0x40);
                D_001F369C = 3;
                D_001F31DC = 1;
            }
        }
    }
}
