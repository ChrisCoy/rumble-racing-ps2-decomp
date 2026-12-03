/* @orig func_0015FDF0 0x0015FDF0 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern u8 *render_item_alloc(void);
extern void render_flush_dirty_state(void);

/*
 * Global variables referenced via gp offsets in the original binary:
 * 0x680: array of 4 words
 * 0x690: array of 4 words
 * 0x6a0: array of 36 words (2 * 2 * 9)
 * 0x730: array of 36 words (2 * 2 * 9)
 * 0x610: pointer / word
 * -0x7b50: pointer to a global struct/context
 */
#define gp_arr680 ((u8 * volatile *)(ps2_gp + 0x680))
#define gp_arr690 ((u8 * volatile *)(ps2_gp + 0x690))
#define gp_arr6a0 ((u8 * volatile *)(ps2_gp + 0x6a0))
#define gp_arr730 ((u8 * volatile *)(ps2_gp + 0x730))
#define gp_ptr610 (*(u8 * volatile *)(ps2_gp + 0x610))
#define gp_ctx7b50 (*(u8 * volatile *)(ps2_gp - 0x7b50))

/*
 * func_0015FDF0:
 * Initializes two 2x2x9 arrays and two 2x2 arrays by repeatedly calling func_0012D5B0,
 * then allocates/obtains an object via func_0012D5B0, updates global context fields,
 * invokes func_0012DF70, and restores previous context fields.
 */
void track_alloc_render_items(void) {
    u8 * volatile *p730;
    u8 * volatile *p6a0;
    u8 * volatile *p690;
    u8 * volatile *p680;
    s32 i;
    s32 j;
    s32 k;
    u8 *ctx;
    u8 *obj;
    u32 saved_610;
    u32 saved_574;
    u32 saved_608;
    u32 saved_60c;

    p730 = gp_arr730;
    p6a0 = gp_arr6a0;
    p690 = gp_arr690;
    p680 = gp_arr680;

    for (i = 0; i < 2; i++) {
        for (j = 0; j < 2; j++) {
            for (k = 0; k < 9; k++) {
                *p730++ = render_item_alloc();
                *p6a0++ = render_item_alloc();
            }
            *p690++ = render_item_alloc();
            *p680++ = render_item_alloc();
        }
    }

    obj = render_item_alloc();
    gp_ptr610 = obj;

    ctx = gp_ctx7b50;
    *(u64 *)(ctx + 0x600) = 0;
    *(u64 *)(ctx + 0x330) = 0;
    *(u64 *)(ctx + 0x3f0) = 0;

    *(u32 *)(obj + 0x7f0) = 0;

    saved_610 = *(u32 *)(ctx + 0x610);
    saved_574 = *(u32 *)(ctx + 0x574);
    saved_608 = *(u32 *)(ctx + 0x608);
    saved_60c = *(u32 *)(ctx + 0x60c);

    *(u32 *)(ctx + 0x610) = 0;
    *(u8 **)(ctx + 0x574) = obj;
    *(u32 *)(ctx + 0x608) = *(u32 *)(obj + 0x7f0);
    *(u32 *)(ctx + 0x60c) = 0x7f;

    render_flush_dirty_state();

    /* 0015FF60..0015FF84: re-read ctx after 0012DF70, read new ctx+0x608 BEFORE restoring saved_608 */
    {
        u32 new_608;
        ctx = gp_ctx7b50;
        new_608 = *(u32 *)(ctx + 0x608);
        *(u32 *)(ctx + 0x610) = saved_610;
        ctx = gp_ctx7b50;
        *(u32 *)(ctx + 0x574) = saved_574;
        ctx = gp_ctx7b50;
        *(u32 *)(ctx + 0x608) = saved_608;
        ctx = gp_ctx7b50;
        *(u32 *)(ctx + 0x60c) = saved_60c;
        *(u32 *)(obj + 0x7f0) = new_608;
    }
}
