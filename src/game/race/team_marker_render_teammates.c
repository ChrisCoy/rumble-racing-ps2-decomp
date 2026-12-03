/* @orig func_001CD190 0x001CD190 */
#include "ps2types.h"

extern void team_marker_draw_one(s32 team_id, void *car_xform);

extern u8 D_00228886;   /* team race mode enabled */
extern u8 D_001F2170;   /* active racer count */
extern u8 D_001F2171[]; /* racer id (stride 8) */
extern u8 D_001F2174[]; /* racer team group (stride 8) */
extern void *D_001F2280[]; /* racer car array */
extern void *D_001F22A0[]; /* player car array */

/* In team mode, draws the overhead team marker above every teammate of player_id. */
void team_marker_render_teammates(s32 player_id) {
    s32 i;
    u8 team_group;
    u8 *player_car;

    if (D_00228886 == 0) {
        return;
    }

    player_car = (u8 *)D_001F22A0[player_id];
    team_group = D_001F2174[(u32)player_car[0x137] * 8];

    for (i = 0; i < (s32)D_001F2170; i++) {
        u8 *car = (u8 *)D_001F2280[i];
        u32 idx = (u32)car[0x137] * 8;
        if ((s8)D_001F2171[idx] == (s8)player_id) {
            continue;
        }
        if (team_group == D_001F2174[idx]) {
            team_marker_draw_one((s32)team_group, car + 0x10);
        }
    }
}
