/* @orig func_00135D20 0x00135D20 */
#include "ps2types.h"

typedef struct CarFxState {
    u8  _pad_00[0x74];
    f32 base_scale;  /* 0x074 */
    u8  _pad_78[0xf8 - 0x78];
    f32 fx_scale;    /* 0x0F8 */
    u32 _unk_fc;     /* 0x0FC */
    f32 fx_rate;     /* 0x100 */
    u32 orbit_fx;    /* 0x104 */
    u32 orbit_active;/* 0x108 */
    u8  _pad_10c[0x174 - 0x10c];
    f32 alt_scale;   /* 0x174 */
    u8  _pad_178[0x180 - 0x178];
    s32 use_alt;     /* 0x180 */
} CarFxState;

/* Initializes a car's FX scale (+0xF8) and clears its orbiting FX handles (+0xFC..+0x108). */
void car_fx_state_init(CarFxState *car) {
    if (car->use_alt != 0) {
        f32 a = car->alt_scale;
        f32 b = car->base_scale;
        f32 max_val = (a <= b) ? b : a;
        car->fx_scale = max_val * 0.9f;
    } else {
        car->fx_scale = car->base_scale;
    }
    car->_unk_fc = 0;
    car->fx_rate = 0.1f;
    car->orbit_active = 0;
    car->orbit_fx = 0;
}
