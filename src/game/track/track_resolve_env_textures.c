/* @orig func_0015FC80 0x0015FC80 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern void *tex_bank_get(s32 a0);
extern s32 tex_bank_find_by_id(void *a0, u16 a1);

/*
 * Global variables referenced via $gp offsets
 */
extern s32 D_001EABE0[]; /* $gp - 0x6b10 */
extern s32 D_001F1ED0[]; /* $gp + 0x07e0 */

/*
 * func_0015FC80
 *
 * Iterates 4 times, unpacking coordinate/tile index pairs from global pairs
 * into 16-bit packed coordinates:
 *   bits [15:6] = (x >> 4) & 0x3FF
 *   bits [5:0]  = (z >> 4) & 0x3F
 * Checks via func_00128600 if the position resolves to an object/tile.
 * If valid, calculates an offset (index * 0x48) added to base pointer + 0xC.
 * Otherwise, falls back to a default coordinate lookup.
 */
void track_resolve_env_textures(void) {
    s32 i;
    s32 *src = D_001EABE0;
    s32 *dst = D_001F1ED0;

    for (i = 0; i < 4; i++) {
        u16 coord = 0;
        void *obj;
        s32 res;

        /* Pack (src[0] >> 4) into bits 6-15, and (src[1] >> 4) into bits 0-5 */
        coord = (coord & 0x3F) | (u16)(((src[0] >> 4) & 0x3FF) << 6);
        coord = (u16)((coord & ~0x3F) | ((src[1] >> 4) & 0x3F));

        obj = tex_bank_get(1);
        res = tex_bank_find_by_id(obj, coord);

        if (res == (s32)0x80000000) {
            u16 fallback_coord = 0;
            void *fb_obj;
            fallback_coord = (fallback_coord & 0x3F) | (u16)(((D_001EABE0[0] >> 4) & 0x3FF) << 6);
            fallback_coord = (u16)((fallback_coord & ~0x3F) | ((D_001EABE0[1] >> 4) & 0x3F));

            fb_obj = tex_bank_get(1);
            if (tex_bank_find_by_id(fb_obj, fallback_coord) == (s32)0x80000000) {
                u8 *base = (u8 *)tex_bank_get(1);
                *dst = *(s32 *)(base + 0xC);
            }
        } else {
            void *base = tex_bank_get(1);
            s32 idx = tex_bank_find_by_id(base, coord);
            *dst = *(s32 *)((u8 *)base + 0xC) + idx * 0x48;
        }

        src += 2;
        dst++;
    }
}
