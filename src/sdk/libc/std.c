/* @orig func_00117BD0 0x00117BD0 */
#include "ps2types.h"

/*
 * func_00117BD0 - Initializes an object/subsystem struct with function pointers,
 * parameters, zeroed fields, and a self-reference pointer.
 */

extern s32 __sread(void *fp, void *buf, s32 nbytes);
extern s32 __swrite(void *fp, const void *buf, s32 count);
extern s32 __sseek(void *fp, s32 offset, s32 whence);
extern void libc_sclose(u8 *ptr);

typedef struct TargetStruct {
    u32 field_00;
    u32 field_04;
    u32 field_08;
    u16 param_val1;     /* 0x0C */
    u16 param_val2;     /* 0x0E */
    u32 field_10;
    u32 field_14;       /* unused / preserved */
    u32 field_18;
    struct TargetStruct *self; /* 0x1C */
    s32 (*fn_aab0)(void *, void *, s32);     /* 0x20 */
    s32 (*fn_ab18)(void *, const void *, s32);     /* 0x24 */
    s32 (*fn_ab98)(void *, s32, s32);     /* 0x28 */
    void (*fn_ac00)(u8 *);     /* 0x2C */
    u8 pad_30[0x54 - 0x30];
    u32 param_val4;     /* 0x54 */
} TargetStruct;

void std(TargetStruct *obj, u16 val1, u16 val2, u32 val4) {
    obj->param_val4 = val4;
    obj->param_val1 = val1;
    obj->param_val2 = val2;

    obj->fn_aab0 = __sread;
    obj->fn_ab18 = __swrite;
    obj->fn_ab98 = __sseek;
    obj->fn_ac00 = libc_sclose;

    obj->field_00 = 0;
    obj->field_04 = 0;
    obj->field_08 = 0;
    obj->field_10 = 0;
    obj->field_18 = 0;
    obj->self = obj;
}
