/* @orig func_00117D98 0x00117D98 */
#include "ps2types.h"

typedef struct SubItem {
    u8 pad[0x58];
} SubItem;

typedef struct TargetStruct {
    u8 pad_00[0x38];
    u32 unk_38;
    void *callback_3c;
    u8 pad_40[0x198];
    u32 unk_1d8;
    u32 unk_1dc;
    SubItem *sub_items_ptr;
    SubItem sub_items[3];
} TargetStruct;

extern void func_00117D78(void);
extern void std(SubItem *obj, u16 val1, u16 val2, TargetStruct *val4);

/*
 * func_00117D98 (__sinit)
 * Initializes a TargetStruct object, sets up callbacks and states,
 * and initializes three sub-items with specific ID parameters.
 */
void __sinit(TargetStruct *obj) {
    SubItem *first_sub;

    first_sub = &obj->sub_items[0];
    obj->callback_3c = (void *)func_00117D78;
    obj->unk_38 = 1;

    std(first_sub, 4, 0, obj);
    std(&obj->sub_items[1], 9, 1, obj);
    std(&obj->sub_items[2], 10, 2, obj);

    obj->sub_items_ptr = first_sub;
    obj->unk_1dc = 3;
    obj->unk_1d8 = 0;
}
