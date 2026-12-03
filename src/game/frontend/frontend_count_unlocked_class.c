/* @orig func_00187690 0x00187690 */
#include "ps2types.h"

/*
 * Callee prototypes
 */
extern u8 frontend_get_car_unlock(s32 row, s32 col);

/*
 * Global data / addresses
 */
struct VehicleEntry {
    u8 pad[4];
    u16 vehicleId;
    u8 pad2[22];
};

extern struct VehicleEntry D_001EAC80[];
extern s8 D_00228887;
extern u8 D_00228722;
extern u8 D_002288B2;
extern s16 D_001EBBE0[][3];

/*
 * func_00187690
 *
 * Counts occurrences matching a given ID (param1) and state condition via func_001A52B0.
 * First checks 36 entries in D_001EAC80, then optionally checks 3 secondary entries
 * in D_001EBBE0 based on flags in D_00228887 and D_00228722.
 */
s32 frontend_count_unlocked_class(s32 vehicleId, s32 param2) {
    s32 count = 0;
    s32 i;

    for (i = 0; i < 36; i++) {
        if ((s32)D_001EAC80[i].vehicleId == vehicleId) {
            if (frontend_get_car_unlock(i, param2) == 1) {
                count++;
            }
        }
    }

    if (D_00228887 != 0 && D_00228722 == 0) {
        for (i = 0; i < 3; i++) {
            s16 val = D_001EBBE0[D_002288B2][i];
            if (val != -1) {
                u32 idx = (u8)val;
                if ((s32)D_001EAC80[idx].vehicleId == vehicleId) {
                    if (frontend_get_car_unlock(idx, param2) == 0) {
                        count++;
                    }
                }
            }
        }
    }

    return count;
}
