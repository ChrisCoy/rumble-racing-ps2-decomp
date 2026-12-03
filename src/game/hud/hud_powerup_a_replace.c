/* @orig func_001D3A50 0x001D3A50 */
#include "ps2types.h"

/*
 * External function declarations
 */
extern u32 hud_sprite_pool_spawn(u32 mgr, u32 config); /* func_001D6510 */
extern void hud_powerup_a_set_blink(u32, u32, s32); /* func_001D2380 */
extern void hud_sprite_enqueue_tweens(u32, void *, s32); /* func_001D2910 */

/*
 * External data / globals accessed via gp-relative addressing
 */
extern u32 *g_hud_mgr;      /* -0x2820($gp): pointer table */
extern f32 D_001EECB0[];     /* -0x2a40($gp): vector / coordinate buffer */
extern f32 D_001EED30;       /* -0x29c0($gp) */
extern f32 D_001EED34;       /* -0x29bc($gp) */
extern f32 D_001EED38;       /* -0x29b8($gp) */
extern f32 D_001EED3C;       /* -0x29b4($gp) */

extern f32 D_001EDB70[];     /* -0x3b80($gp): grid / dimension table */
extern f32 D_001EDC1C[];     /* -0x3ad4($gp): scale factor table */
extern f32 D_001EDB68[];     /* -0x3b88($gp): step x table */
extern f32 D_001EDB74[];     /* -0x3b7c($gp): step y table */
extern f32 D_001EDB60[];     /* -0x3b90($gp): origin x table */
extern f32 D_001EDB6C[];     /* -0x3b84($gp): step z table */
extern f32 D_001EDB78[];     /* -0x3b78($gp): offset table */
extern f32 D_001EDB64[];     /* -0x3b8c($gp): origin y table */

/*
 * func_001D3A50:
 * Initializes an entity/slot record at (base + index * 8 + 0xbb0), calls func_001D6510
 * to allocate/retrieve an object handle, registers it into a global table indexed by
 * slot byte (stride 0x50), notifies func_001D2380, and then calculates 2D/3D grid-aligned
 * positions based on a grid config index at obj+0xc46 and index % / , finally calling func_001D2910.
 */
void hud_powerup_a_replace(u32 obj, s32 index, u32 slot_in)
{
    u8 slot = (u8)slot_in;
    u32 slot_entry;
    u32 table_entry;
    u32 handle;
    u32 grid_idx;
    s32 grid_w;
    s32 q;
    s32 r;
    f32 fq;
    f32 fr;
    f32 scale;
    f32 posX;
    f32 posY;

    /* Base + index * 8 */
    slot_entry = obj + ((u32)index << 3);

    /* Store pointer into global slot table (stride 0x50 bytes) */
    table_entry = (u32)g_hud_mgr + (u32)slot * 0x50;
    *(u32 *)(table_entry + 0x48) = obj + 0xc89;

    /* Obtain object handle */
    handle = hud_sprite_pool_spawn(obj + 0xc14, table_entry);

    *(u32 *)(slot_entry + 0xbb4) = handle;
    *(u8 *)(slot_entry + 0xbb0) = slot;

    hud_powerup_a_set_blink(obj, index, 3);

    /* Grid configuration index from object header at +0xc46 */
    grid_idx = (u32)*(u8 *)(obj + 0xc46) << 8;

    /* Grid width as float converted to int for division/modulo */
    grid_w = (s32)*(f32 *)((u8 *)D_001EDB70 + grid_idx);

    q = index / grid_w;
    r = index % grid_w;

    fq = (f32)q;
    fr = (f32)r;

    scale = *(f32 *)((u8 *)D_001EDC1C + grid_idx);

    /* Calculate X coordinate */
    posX = *(f32 *)((u8 *)D_001EDB60 + grid_idx) +
           scale * (*(f32 *)((u8 *)D_001EDB74 + grid_idx) * fq +
                    *(f32 *)((u8 *)D_001EDB68 + grid_idx) * fr);

    D_001EED38 = posX;
    D_001EED30 = posX;

    /* Calculate Y coordinate */
    posY = *(f32 *)((u8 *)D_001EDB64 + grid_idx) +
           scale * (*(f32 *)((u8 *)D_001EDB78 + grid_idx) * fq +
                    *(f32 *)((u8 *)D_001EDB6C + grid_idx) * fr);

    D_001EED3C = posY;
    D_001EED34 = posY;

    hud_sprite_enqueue_tweens(handle, D_001EECB0, 1);
}
