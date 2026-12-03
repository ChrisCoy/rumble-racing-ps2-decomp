/* @orig func_0015EC90 0x0015EC90 */
#include "ps2types.h"

extern void skidmark_evict_oldest(void *emitter);
extern void skidmark_extrude_vertex(void *emitter, void *vert_slot, void *pos, void *dir, void *step, s32 mode);

/* Appends a new skidmark quad to the active strip, evicting the oldest vertex if the ring is full. */
void skidmark_append_quad(u8 *emitter, void *pos, void *dir, void *step) {
    u128 scratch;
    s16 strip_idx = *(s16 *)(emitter + 0x72);
    u8 *strip = *(u8 **)(emitter + 0x8c) + (s32)strip_idx * 26;

    skidmark_evict_oldest(emitter);

    if (!(strip[4] & 4)) {
        s16 start_vert = *(s16 *)strip;
        u8 *start_slot = *(u8 **)(emitter + 0x88) + (s32)start_vert * 48;
        skidmark_extrude_vertex(emitter, start_slot, &scratch, dir, step, 1);
        strip[4] |= 4;
    }

    {
        s16 write_idx = *(s16 *)(emitter + 0x70);
        u8 *write_slot = *(u8 **)(emitter + 0x88) + (s32)write_idx * 48;
        skidmark_extrude_vertex(emitter, write_slot, pos, dir, step, 2);
    }

    {
        s32 capacity = *(s32 *)(emitter + 0x78);
        s16 cur = *(s16 *)(emitter + 0x70);
        if (cur < capacity - 1) {
            *(s16 *)(emitter + 0x70) = cur + 1;
        } else {
            *(s16 *)(emitter + 0x70) = 0;
        }
    }
}
