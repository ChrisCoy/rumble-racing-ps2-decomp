/* @orig func_001D2380 0x001D2380 */
#include "ps2types.h"

struct Entry {
    u8 index;
    u8 mode;
    u16 unk2;
    u32 data;
};

struct ElementData {
    u8 pad0[0x14];
    f32 f14;        /* 0x14 */
    f32 f18;        /* 0x18 */
    u8 pad1c[0x04];
    u8 buf20[0x10]; /* 0x20 */
    u8 buf30[0x30]; /* 0x30 */
    u8 buf60[0x10]; /* 0x60 */
    u8 buf70[0x10]; /* 0x70 */
};

_Static_assert(sizeof(struct ElementData) == 0x80, "ElementData size");

extern struct ElementData D_001E5060[];

extern u32 hud_sprite_get_sub(u32 value); /* func_001D6770 */
extern void hud_sprite_sub_set_bounds(u32 handle, void *p1, void *p2); /* func_001D6790 */
extern void hud_sprite_sub_start_blink(f32 val, f32 f1, f32 f2, u32 handle, u32 flag); /* func_001D66F0 */

/*
 * func_001D2380:
 * Updates mode and triggers audio/visual effect processing for the specified element.
 */
void hud_powerup_a_set_blink(u8 *base, s32 index, u32 mode_in)
{
    struct Entry *entry = (struct Entry *)(base + index * 8 + 0xbb0);
    u32 handle;
    u8 elemIdx;
    u8 mode = (u8)mode_in;

    entry->mode = mode;
    handle = hud_sprite_get_sub(entry->data);

    if (mode == 3) {
        elemIdx = entry->index;
        hud_sprite_sub_set_bounds(handle, &D_001E5060[elemIdx].buf60, &D_001E5060[elemIdx].buf70);
        hud_sprite_sub_start_blink(D_001E5060[elemIdx].f14, 1.0f, 0.5f, handle, 0);
    } else if (mode == 4) {
        elemIdx = entry->index;
        hud_sprite_sub_set_bounds(handle, &D_001E5060[elemIdx].buf20, &D_001E5060[elemIdx].buf30);
        hud_sprite_sub_start_blink(D_001E5060[elemIdx].f18, 0.0f, 0.0f, handle, 1);
    }
}
