/* @orig func_001D1880 0x001D1880 */
#include "ps2types.h"

/*
 * Disassembly analysis & notes:
 * 001D1880: addiu $sp, $sp, -0x20
 * 001D1884: sd $ra, 0x10($sp)   (disassembled weirdly as addu.qb/7fbf0010: standard PS2 R5900 sd $ra, 0x10($sp))
 * 001D1888: sd $s0, 0x00($sp)   (disassembled as ext/7fb00000: standard PS2 R5900 sd $s0, 0($sp))
 * 001D188C: jal func_001D01A0
 * 001D1890: move $s0, $a0       (70808628 or delay slot move $s0, $a0: 0x0080802d)
 * 001D1894: andi $v1, $v0, 0xff
 * 001D1898: slti $v1, $v1, 3
 * 001D189C: bnez $v1, 0x1d18cc
 * 
 * If return value of func_001D01A0() >= 3:
 *   checks (D_00xxxxxx[obj->idx1] & 0x1000)
 * If < 3:
 *   checks (D_00xxxxxx[obj->idx1] & 0x40)
 *
 * If the condition bit is set:
 *   loads 4 floats from a table indexed by obj->idx2 * 256 (struct or array of floats)
 *   $f12 from base - 0x3aec + offset
 *   $f13 from base - 0x3ae8 + offset
 *   $f14 from base - 0x3ae4 + offset
 *   $f15 from base - 0x3ae0 + offset
 *   and $a0 = obj->field_c90 (lw $a0, 0xc90($s0))
 *   calls func_001CAB30(f12, f13, f14, f15, obj->field_c90)
 *   then calls func_001CAA30(obj->field_c90)
 *
 * Epilogue:
 *   ld $ra, 0x10($sp) (aver_u.h / 7bbf0010)
 *   ld $s0, 0x00($sp) (xori.b / 7bb00000)
 *   jr $ra
 *   addiu $sp, $sp, 0x20
 */

typedef struct TrackDataEntry {
    f32 val0;
    f32 val1;
    f32 val2;
    f32 val3;
    u8 pad[240];
} TrackDataEntry;

typedef struct TargetObj {
    u8 pad_0[0xc46];
    u8 mode_idx;      /* 0xc46 */
    u8 flags_idx;     /* 0xc47 */
    u8 pad_c48[0x48];
    void *item_ptr;   /* 0xc90 */
} TargetObj;

extern u32 D_001EDB40[]; /* -0x3bb0($gp) mapped table */
extern TrackDataEntry D_001EDC04[]; /* -0x3aec($gp) mapped table */

extern s32 hud_get_player_mode(void *obj);
extern void minimap_set_rect(s32 index, f32 x, f32 y, f32 z, f32 w);
extern void minimap_render_player(s32 index);

/*
 * Checks conditions based on game state / player object flags and triggers
 * sound/camera/particle updates if the corresponding flag bit is active.
 */
void hud_draw_minimap(TargetObj *obj) {
    u8 count = (u8)hud_get_player_mode(obj);
    u32 flags = GP32(-0x3bb0 + obj->flags_idx * 4);

    if (count < 3) {
        if (!(flags & 0x40)) {
            return;
        }
    } else {
        if (!(flags & 0x1000)) {
            return;
        }
    }

    {
        u32 idx = obj->mode_idx;
        /* gp-relative table of 0x100-byte records; four floats at gp-0x3aec + idx*0x100 */
        TrackDataEntry *entry = (TrackDataEntry *)(ps2_gp - 0x3aec + idx * 0x100);
        minimap_set_rect((s32)(u32)obj->item_ptr, entry->val0, entry->val1, entry->val2, entry->val3);
        minimap_render_player((s32)(u32)obj->item_ptr);
    }
}
