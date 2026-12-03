#include "ps2types.h"

extern s32 D_00000BB0[];                                     /* human player car pointers [0..1] */
extern s64 race_calc_progress_delta(s32 car_a, s32 car_b);   /* func_00175930 */

/*
 * race_dist_to_nearest_player (@orig func_00175A10)
 *
 * Evaluates race_calc_progress_delta against up to 2 human player cars in
 * D_00000BB0 and returns the signed progress delta with minimum |delta|.
 */
s64 race_dist_to_nearest_player(s32 car)
{
    s32 *player_ptr;
    s32 best_player;
    s64 best_delta;
    s32 i;

    player_ptr = D_00000BB0;
    best_player = 0;
    best_delta = 0;
    i = 0;

    do {
        s32 player = *player_ptr;
        if (player != 0) {
            s64 delta = race_calc_progress_delta(car, player);
            s32 cur = (s32)delta;
            s32 best = (s32)best_delta;
            s32 abs_cur = (cur ^ (cur >> 31)) - (cur >> 31);
            s32 abs_best = (best ^ (best >> 31)) - (best >> 31);

            if (best_player == 0 || abs_cur < abs_best) {
                best_player = *player_ptr;
                best_delta = delta;
            }
        }
        i++;
        player_ptr++;
    } while (i < 2);

    return best_delta;
}
