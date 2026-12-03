/* @orig func_001A54E0 0x001A54E0 */
#include "ps2types.h"

extern void frontend_draw_car_thumb_clipped(s8 car_id, s8 tier, s32 y, s32 x, s32 a4, s32 a5);
extern u8 *D_001F28FC;

/* Draws car-select grid rows [start_row..end_row] for player_idx at computed screen coordinates. */
void frontend_draw_car_grid_rows(s32 player_idx, s32 start_row, s32 end_row, s32 apply_scroll)
{
    u8 *fe = D_001F28FC;
    s32 step_y;
    s32 pos_x;
    s32 pos_y;
    s32 i;
    s32 row_off;

    if (fe[0x461] == 1) {
        step_y = 0x6b;
        pos_x = 0x23;
        pos_y = start_row * 0x6b + 0x82;
    } else {
        step_y = 0x5b;
        pos_x = (player_idx == 0) ? 0x1a : (-9 + 0x1a);
        pos_y = start_row * 0x5b + 0xae;
    }

    if (apply_scroll != 0) {
        pos_y += *(s16 *)&fe[0x7c2 + player_idx * 2];
    }

    if (start_row <= end_row) {
        row_off = start_row * 3;
        for (i = start_row; i <= end_row; i++) {
            u8 *entry = &fe[player_idx * 12 + row_off];
            s8 car_id = *(s8 *)&entry[0x7aa];
            s8 tier = *(s8 *)&entry[0x7a9];

            frontend_draw_car_thumb_clipped(car_id, tier, pos_y, pos_x, 0, 1);

            pos_y += step_y;
            row_off += 3;
        }
    }
}
