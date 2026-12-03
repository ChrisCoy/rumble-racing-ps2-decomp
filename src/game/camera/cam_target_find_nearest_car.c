/* @orig func_00156C80 0x00156C80 */
#include "ps2types.h"

extern s32 D_00000B80;   /* active car count */
extern void *D_00000B90[]; /* active car actor list */
extern f32 sqrtf(f32);

typedef struct CamRigIgnore {
    u8    _pad_00[8];
    void *ignore_actor;
} CamRigIgnore;

typedef struct CarPosView {
    u8  _pad_00[0x40];
    f32 pos[4];
} CarPosView;

/* Finds the closest car within 7.5 units of ref_pos, skipping header->ignore_actor. */
void *cam_target_find_nearest_car(CamRigIgnore *header, const f32 *ref_pos) {
    s32 i = 0;
    f32 min_dist = 7.5f;
    void *best_car = NULL;

    while (i < D_00000B80) {
        CarPosView *car = (CarPosView *)D_00000B90[i];
        if (car == (CarPosView *)header->ignore_actor) {
            i++;
            continue;
        }

        f32 diff[4];
        diff[0] = car->pos[0] - ref_pos[0];
        diff[1] = car->pos[1] - ref_pos[1];
        diff[2] = car->pos[2] - ref_pos[2];
        f32 dist = sqrtf(diff[0] * diff[0] + diff[1] * diff[1] + diff[2] * diff[2]);
        if (dist < min_dist) {
            min_dist = dist;
            best_car = car;
        }
        i++;
    }

    return best_car;
}
