/* @orig func_001B6990 0x001B6990 */
#include "ps2types.h"

/* Forward declarations */
void particle_sys_init(void);
extern void particle_shapes_init(void);
extern u8 *render_item_alloc(void);
extern void render_flush_dirty_state(void);

/* Global variables and structs at gp offsets */
#define gp_table3330 ((volatile u64 *)(ps2_gp + 0x3330))
#define gp_flag3398  GP32(0x3398)
#define gp_ptr33a0   GP32(0x33A0)
#define gp_ptr3318   (*(u8 * volatile *)(ps2_gp + 0x3318))
#define gp_ptr3314   (*(u8 * volatile *)(ps2_gp + 0x3314))
#define gp_ptr3310   (*(u8 * volatile *)(ps2_gp + 0x3310))
#define gp_ctx7b50   (*(u8 * volatile *)(ps2_gp - 0x7B50))

/*
 * func_001B6990: Initializes graphics / DMA context buffers, configures
 * GIF/GS registers, and invokes func_0012DF70 twice with temporary context switches.
 */
void particle_sys_init(void) {
    s32 i;
    u8 *gpObj;
    u8 *s4;
    u32 saved610, saved574, saved608, saved60c;
    u32 tempVal;

    gp_flag3398 = 0;

    i = 0;
    do {
        i += 2;
        gp_table3330[i - 2] = 0;
        gp_table3330[i - 1] = 0;
    } while (i < 11);

    if (i < 13) {
        do {
            gp_table3330[i] = 0;
            i++;
        } while (i < 13);
    }

    particle_shapes_init();
    gp_ptr33a0 = 0;
    gp_ptr3318 = render_item_alloc();
    gp_ptr3314 = render_item_alloc();
    gp_ptr3310 = render_item_alloc();

    s4 = gp_ptr3314;
    *(u32 *)(s4 + 0x7F0) = 0;

    gpObj = gp_ctx7b50;
    *(u64 *)(gpObj + 0x2C0) = 0x3180BULL;
    *(u64 *)(gpObj + 0x330) |= 0x2000000ULL;
    *(u64 *)(gpObj + 0x380) = 0x3180BULL;
    *(u64 *)(gpObj + 0x3F0) |= 0x2000000ULL;

    saved610 = *(u32 *)(gpObj + 0x610);
    tempVal = *(u32 *)(s4 + 0x7F0);
    saved574 = *(u32 *)(gpObj + 0x574);
    saved608 = *(u32 *)(gpObj + 0x608);
    saved60c = *(u32 *)(gpObj + 0x60C);

    *(u32 *)(gpObj + 0x610) = 0;
    *(u8 **)(gpObj + 0x574) = s4;
    *(u32 *)(gpObj + 0x608) = tempVal;
    *(u32 *)(gpObj + 0x60C) = 0x7F;

    render_flush_dirty_state();

    gpObj = gp_ctx7b50;
    tempVal = *(u32 *)(gpObj + 0x608);
    *(u32 *)(gpObj + 0x610) = saved610;
    *(u32 *)(gpObj + 0x574) = saved574;
    *(u32 *)(gpObj + 0x608) = saved608;
    *(u32 *)(gpObj + 0x60C) = saved60c;
    *(u32 *)(s4 + 0x7F0) = tempVal;

    s4 = gp_ptr3310;
    *(u32 *)(s4 + 0x7F0) = 0;

    gpObj = gp_ctx7b50;
    *(u8 *)(gpObj + 0x2A4) &= 0xFE;
    *(u64 *)(gpObj + 0x330) |= 0x1000ULL;
    *(u8 *)(gpObj + 0x364) &= 0xFE;
    *(u64 *)(gpObj + 0x3F0) |= 0x1000ULL;

    *(u64 *)(gpObj + 0x2C0) = 0x5180BULL;
    *(u64 *)(gpObj + 0x330) |= 0x2000000ULL;
    *(u64 *)(gpObj + 0x380) = 0x5180BULL;
    *(u64 *)(gpObj + 0x3F0) |= 0x2000000ULL;

    saved610 = *(u32 *)(gpObj + 0x610);
    tempVal = *(u32 *)(s4 + 0x7F0);
    saved574 = *(u32 *)(gpObj + 0x574);
    saved608 = *(u32 *)(gpObj + 0x608);
    saved60c = *(u32 *)(gpObj + 0x60C);

    *(u32 *)(gpObj + 0x610) = 0;
    *(u8 **)(gpObj + 0x574) = s4;
    *(u32 *)(gpObj + 0x608) = tempVal;
    *(u32 *)(gpObj + 0x60C) = 0x7F;

    render_flush_dirty_state();

    gpObj = gp_ctx7b50;
    tempVal = *(u32 *)(gpObj + 0x608);
    *(u32 *)(gpObj + 0x610) = saved610;
    *(u32 *)(gpObj + 0x574) = saved574;
    *(u32 *)(gpObj + 0x608) = saved608;
    *(u32 *)(gpObj + 0x60C) = saved60c;
    *(u32 *)(s4 + 0x7F0) = tempVal;
}
