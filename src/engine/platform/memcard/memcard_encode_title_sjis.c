/* @orig func_0018C050 0x0018C050 */
#include "ps2types.h"

extern u32 strlen(const char *str); /* func_0011B058 */
extern u32 heap_alloc(u32 size, s32 mode, u32 alignment); /* func_00120E60 */
extern void util_mem_set(void *dest, u32 val, u32 size); /* func_001209B0 */
extern u16 memcard_ascii_to_sjis(u8 c); /* func_001C4D10 */

extern u8 D_001E89C8[];
extern u16 *D_0022D744;

/**
 * Converts the ASCII game title "Rumble Racing" (D_001E89C8) into a newly
 * allocated Shift-JIS 16-bit string stored in D_0022D744 for PS2 icon.sys.
 *
 * @orig func_0018C050
 */
void memcard_encode_title_sjis(void)
{
    const char *src;
    u16 *dst;
    s32 len;
    s32 i;

    src = (const char *)D_001E89C8;
    D_0022D744 = NULL;

    len = strlen(src);
    D_0022D744 = (u16 *)heap_alloc((len + 1) * sizeof(u16), 2, 0);

    len = strlen(src);
    util_mem_set(D_0022D744, 0, (len + 1) * sizeof(u16));

    len = strlen(src);
    dst = D_0022D744;
    if (len > 0) {
        i = 0;
        do {
            dst[i] = memcard_ascii_to_sjis((u8)src[i]);
            i++;
        } while (i < len);
    }
}
