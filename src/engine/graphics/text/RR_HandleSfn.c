/* @orig func_0012B920 0x0012B920 */
#include "ps2types.h"
#include "engine/graphics/text.h"

extern void text_load_font(u32 slot, u32 font_data, u32 compressed); /* func_0012B2F0 */
extern void heap_free(void *arg0); /* func_00121230 */

/**
 * RR_HandleSfn - handler for the 'Sfn' (font) resource chunk. The chunk's first word is the font file image and the
 * word at +0x20 holds the manager slot in its low bits and 0x80 when the image is compressed; the font is built with
 * text_load_font and the chunk descriptor itself is released with heap_free.
 * @orig func_0012B920
 */
void RR_HandleSfn(u32 *chunk)
{
    u32 slot_flags = chunk[8];
    u32 compressed = (slot_flags & 0x80) != 0;

    text_load_font(slot_flags & ~0x80, chunk[0], compressed);
    heap_free(chunk);
}
