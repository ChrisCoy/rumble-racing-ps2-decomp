/* @orig func_001CAFB0 0x001CAFB0 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern void spr_vif_flush(void);
extern u32 heap_alloc(s32 arg0, s32 arg1, s32 arg2);
extern void heap_free(u32 arg0);
extern u32 fx_weather_build_vif(void *arg0, u32 arg1, s32 arg2);
extern void fx_weather_init_particles(void *arg0);

/*
 * Global variables / data
 */
extern u8 *D_001ED950; /* Represents -0x3da0($gp) / global pointer */
extern u32 *D_001ED930;
extern u32 *D_001ED9F4; /* Represents -0x3cfc($gp) */

typedef struct GlobalContext {
    u8 pad0[0xc];
    void (**vtable)(void *);
    u8 state;
} GlobalContext;

typedef struct SoundChannelState {
    u32 unk0;
    u32 unk4;
    s32 value;
    u32 handle1;
    u32 handle2;
} SoundChannelState;

/**
 * Initializes and configures sound/audio parameters based on mode flag.
 *
 * @param mode Mode selector (checked with & 1)
 */
void fx_weather_setup(u32 mode) {
    s32 param1;
    s32 param2;
    u32 handle;
    struct { s32 count; u32 handle; } sv;   /* sp+0x58 / sp+0x5C: 001CAD20 reads both (like chan->value/handle1) */
    GlobalContext *ctx;
    /* the original reloads -0x3cfc($gp) (D_001ED9F4) before every use */
#define chan ((SoundChannelState *)*(u32 *volatile *)&D_001ED9F4)

    ctx = (GlobalContext *)D_001ED950; /* lw $s0, -0x3da0($gp) */
    if ((mode & 1) != 0) {
        param1 = 0x190;
        param2 = 0x32;
    } else {
        param1 = 0x64;
        param2 = 0x15e;
    }

    spr_vif_flush();

    ctx->state = 4;
    ctx->vtable = (void (**)(void *))0x001ED930;
    ((void (*)(void))ctx->vtable[0])();
    ((void (*)(void *))ctx->vtable[3])(&sv);

    sv.handle = heap_alloc(param1 << 7, 2, 0x10);
    sv.count = param1;
    fx_weather_init_particles(&sv);

    chan->unk4 = fx_weather_build_vif(&sv, chan->unk0, 0x7d0);
    heap_free(sv.handle);

    ((void (*)(void *))ctx->vtable[3])(&chan->value);

    handle = heap_alloc(param2 << 7, 2, 0x10);
    chan->handle2 = handle;
    chan->handle1 = handle;
    chan->value = param2;
    fx_weather_init_particles(&chan->value);
}
