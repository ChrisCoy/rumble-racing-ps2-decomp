/* @orig func_00137780 0x00137780 */
#include "ps2types.h"

struct State {
    u8 pad_000[0xa1c];
    f32 angle_y; /* 0xa1c */
    f32 angle_z; /* 0xa20 */
    f32 angle_x; /* 0xa24 */
};

extern void car_stunt_push_move(struct State *state, u8 value);

/*
 * Checks rotation angles (x at 0xa24, y at 0xa1c, z at 0xa20) against a threshold (scale * pi).
 * If an angle exceeds the threshold, adjusts it by pi, notifies func_00137460 with an action code,
 * and clears the other two rotation components.
 */
void car_stunt_track_rotations(struct State *state, f32 scale) {
    const f32 pi = 3.14159274f; /* 0x40490fdb */
    f32 threshold = pi * scale;
    f32 neg_threshold = -threshold;

    if (state->angle_x > threshold) {
        state->angle_x -= pi;
        car_stunt_push_move(state, 4);
        state->angle_y = 0.0f;
        state->angle_z = 0.0f;
    } else if (state->angle_x < neg_threshold) {
        state->angle_x += pi;
        car_stunt_push_move(state, 5);
        state->angle_y = 0.0f;
        state->angle_z = 0.0f;
    } else {
        if (state->angle_y > threshold) {
            state->angle_y -= pi;
            car_stunt_push_move(state, 1);
            state->angle_x = 0.0f;
            state->angle_z = 0.0f;
        } else if (state->angle_y < neg_threshold) {
            state->angle_y += pi;
            car_stunt_push_move(state, 0);   /* por $a1,$zero,$zero at 0x13783C (not 2) */
            state->angle_x = 0.0f;
            state->angle_z = 0.0f;
        }

        if (state->angle_z > threshold) {
            state->angle_z -= pi;
            car_stunt_push_move(state, 2);
            state->angle_x = 0.0f;
            state->angle_y = 0.0f;
        } else if (state->angle_z < neg_threshold) {
            state->angle_z += pi;
            car_stunt_push_move(state, 3);
            state->angle_x = 0.0f;
            state->angle_y = 0.0f;
        }
    }
}
