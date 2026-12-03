/* @orig func_001A5B00 0x001A5B00 */
#include "ps2types.h"

/* Callee declarations */
extern void ui_sprite_slot_free(s32 arg0);
extern void* ipu_decode_image(u32 arg0, u32 arg1);

/* Struct for the entry stored in the table at D_00001440 */
struct Entry {
    u8 active;          /* +0x00 */
    u8 pad[3];
    s32 param_3;        /* +0x04 */
    s32 param_4;        /* +0x08 */
    s32 param_5;        /* +0x0C */
    s32 param_6;        /* +0x10 */
    u8 pad14[0x0C];     /* +0x14 */
    void *obj;          /* +0x20 (gp+0x1460 - gp+0x1440) */
};                      /* stride 0x24: sll 3 + add + sll 2 = idx * 36 */
_Static_assert(__builtin_offsetof(struct Entry, obj) == 0x20, "obj");
_Static_assert(sizeof(struct Entry) == 0x24, "stride");

struct ObjHeader {
    u32 id;             /* +0x00 */
    u32 pad[8];
    u32 type;           /* +0x24 */
};

struct ScaleObj {
    u8 pad[0x1C];
    f32 scaleX;         /* +0x1C */
    f32 scaleY;         /* +0x20 */
};

/* Globals located relative to GP */
extern struct Entry D_00001440[];

/**
 * Initializes and scales an object entry based on specified dimensions/parameters.
 */
void ui_load_gimg_to_slot(s32 index, s32 entryIdx, s32 p3, s32 p4, s32 p5, s32 p6) {
    struct ObjHeader *header;
    struct ScaleObj *obj;

    ui_sprite_slot_free(entryIdx);

    /* lw 0x120c($gp): the global HOLDS the frontend object pointer; the table is at obj + 0x40c */
    header = *(struct ObjHeader **)((u8 *)GP32(0x120C) + index * 4 + 0x40C);
    if (header != NULL) {
        obj = (struct ScaleObj *)ipu_decode_image(header->id, header->type);

        D_00001440[entryIdx].obj = obj;
        D_00001440[entryIdx].active = 1;
        D_00001440[entryIdx].param_3 = p3;
        D_00001440[entryIdx].param_4 = p4;
        D_00001440[entryIdx].param_5 = p5;
        D_00001440[entryIdx].param_6 = p6;

        obj->scaleX = obj->scaleX * ((f32)p5 / (f32)p3);
        obj->scaleY = obj->scaleY * ((f32)p6 / (f32)p4);
    }
}
