/* @orig func_00128650 0x00128650 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern u32 tex_bank_find_by_id(u8 *base, u32 id); /* func_00128600 */
extern void *heap_alloc(s32 size, s32 alignment, s32 type); /* func_00120E60 */
extern void util_mem_set(void *ptr, s32 val, s32 size); /* func_001209B0 */
extern void sceGsSetDefLoadImage(void *stack_buf, s16 h1, s16 h2, s8 type, s32 pad1, s32 pad2, s32 shift_val, s16 h3); /* func_00100DC8 */
extern void FlushCache(s32 mode); /* func_00109620 */
extern s32 sceGsSyncPath(s32 mode); /* func_00100AB0 */
extern void sceGsExecLoadImage(void *stack_buf, void *buffer); /* func_001010F0 */
extern void heap_free(void *buffer); /* func_00121230 */

/*
 * func_00128650
 *
 * Allocates and initializes an image or texture buffer based on an indexed
 * texture/surface structure, then loops over its mip levels or sub-elements,
 * processing and flushing cache for each level before finalizing.
 */
void tex_bank_clear_texture(u8 *base, u32 id)
{
    u8 stack_buf[96] __attribute__((aligned(16)));
    u32 index;
    u8 *entry;
    u8 *sub_entry;
    s8 bpp_type;
    s32 bits_per_pixel;
    u16 width;
    u16 height;
    s32 total_bits;
    s32 byte_size;
    void *buffer;
    s32 i;

    index = tex_bank_find_by_id(base, id);
    entry = *(u8 **)(base + 0xc) + index * 72; // index * 0x48

    bpp_type = *(s8 *)(entry + 0x30);
    switch (bpp_type) {
    case 0x24:
    case 0x2c:
    case 0x14:
        bits_per_pixel = 4;
        break;
    case 0x13:
        bits_per_pixel = 8;
        break;
    case 0x02:
        bits_per_pixel = 16;
        break;
    case 0x01:
        bits_per_pixel = 24;
        break;
    case 0x00:
        bits_per_pixel = 32;
        break;
    default:
        bits_per_pixel = 32;
        break;
    }

    width = *(u16 *)(entry + 0x3e);
    height = *(u16 *)(entry + 0x40);

    total_bits = (s32)width * (s32)height * bits_per_pixel;
    if (total_bits < 0) {
        total_bits += 7;
    }
    byte_size = total_bits >> 3;

    buffer = heap_alloc(byte_size, 1, 0x10);
    util_mem_set(buffer, 0, byte_size);

    sub_entry = entry;
    for (i = 0; i < (s32)*(s8 *)(entry + 0x31); i++) {
        s32 shifted_width = (s32)(*(u16 *)(entry + 0x3e)) >> i;
        s16 val = (s16)shifted_width;

        sceGsSetDefLoadImage(
            stack_buf,
            *(s16 *)(sub_entry + 8),
            *(s16 *)(sub_entry + 10),
            *(s8 *)(entry + 0x30),
            0,
            0,
            val,
            *(s16 *)(sub_entry + 6)
        );

        FlushCache(0);
        sceGsSyncPath(0);
        sceGsExecLoadImage(stack_buf, buffer);

        sub_entry += 12;
    }

    sceGsSyncPath(0);
    heap_free(buffer);
}
