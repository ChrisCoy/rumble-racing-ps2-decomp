/* @orig func_001BB5A0 0x001BB5A0 */
#include "ps2types.h"

/*
 * Structure representation for entries at DAT_001ed120 (D_001ED120).
 * Array of 16-byte structs starting at offset 0x20 and offset 0xCA0.
 * Offset 0xCA0 - 0x20 = 0xC80 = 200 * 16 bytes = 200 elements.
 */
typedef struct Vec4 {
    f32 x;
    f32 y;
    f32 z;
    f32 w;
} Vec4;

typedef struct GameData_001ED120 {
    u8 pad0[0x20];
    Vec4 table1[200];
    Vec4 table2[200];
    u8 pad1[0x1948 - (0x20 + 200 * sizeof(Vec4) + 200 * sizeof(Vec4))];
    s32 count;
} GameData_001ED120;

extern GameData_001ED120 *D_001ED120;

/*
 * func_001BB5A0
 * Initializes color/coordinate curves across 4 10-step phases (40 points)
 * followed by copying index 1 (offset 0x30 / 0xCB0) to index 41 (offset 0x20 + idx*16),
 * and updates total count at offset 0x1948.
 */
void fx_sun_build_flare_tables(void)
{
    GameData_001ED120 *data = D_001ED120;
    s32 idx = 1;
    s32 i;

    for (i = 0; i < 10; i++) {
        data->table1[idx].x = (f32)i * 0.1f;
        data->table1[idx].y = 1.0f;
        data->table1[idx].z = 1.0f;
        data->table1[idx].w = 1.0f;
        data->table2[idx].x = 0.0f;
        data->table2[idx].y = 0.0f;
        data->table2[idx].z = 0.0f;
        data->table2[idx].w = 0.0f;
        idx++;
    }

    for (i = 0; i < 10; i++) {
        data->table1[idx].x = 1.0f;
        data->table1[idx].y = 1.0f - (f32)i * 0.1f;
        data->table1[idx].z = 1.0f;
        data->table1[idx].w = 1.0f;
        data->table2[idx].x = 0.0f;
        data->table2[idx].y = 0.0f;
        data->table2[idx].z = 0.0f;
        data->table2[idx].w = 0.0f;
        idx++;
    }

    for (i = 0; i < 10; i++) {
        data->table1[idx].x = 1.0f - (f32)i * 0.1f;
        data->table1[idx].y = 0.0f;
        data->table1[idx].z = 1.0f;
        data->table1[idx].w = 1.0f;
        data->table2[idx].x = 0.0f;
        data->table2[idx].y = 0.0f;
        data->table2[idx].z = 0.0f;
        data->table2[idx].w = 0.0f;
        idx++;
    }

    for (i = 0; i < 10; i++) {
        data->table1[idx].x = 0.0f;
        data->table1[idx].y = (f32)i * 0.1f;
        data->table1[idx].z = 1.0f;
        data->table1[idx].w = 1.0f;
        data->table2[idx].x = 0.0f;
        data->table2[idx].y = 0.0f;
        data->table2[idx].z = 0.0f;
        data->table2[idx].w = 0.0f;
        idx++;
    }

    data->table1[idx] = data->table1[1];
    data->table2[idx] = data->table2[1];

    data->count = idx + 1;
}
