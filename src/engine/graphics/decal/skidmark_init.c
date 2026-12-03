/* @orig func_0015E620 0x0015E620 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern void *heap_alloc(s32 size, s32 arg1, s32 arg2);
extern void heap_free(void *ptr);
extern s32 decal_pool_create(void);

/*
 * Struct definitions matching offsets in func_0015E620
 */
struct SubItem {
    s16 field_0;
    s16 field_2;
    u8 field_4;
    u8 pad_5[3];
    s16 entries[5]; /* accessed at offset 8 + k * 4: actually 5 shorts with 4-byte stride */
    u8 pad_1e[2];
};

struct Obj {
    s32 field_0;              /* 0x00 */
    u8 pad_04[0x2c];
    u8 field_30;             /* 0x30 */
    u8 field_31;             /* 0x31 */
    u8 pad_32[2];
    s32 field_34;            /* 0x34 */
    u8 field_38;             /* 0x38 */
    u8 pad_39[3];
    f32 field_3c;            /* 0x3C */
    u8 field_40;             /* 0x40 */
    u8 field_41;             /* 0x41 */
    u8 pad_42[6];
    s32 field_48;            /* 0x48 */
    u8 pad_4c[0x24];
    s16 field_70;            /* 0x70 */
    s16 field_72;            /* 0x72 */
    s16 field_74;            /* 0x74 */
    u8 field_76;             /* 0x76 */
    u8 field_77;             /* 0x77 */
    s32 count_78;            /* 0x78 */
    s32 count_7c;            /* 0x7C */
    f32 field_80;            /* 0x80 */
    f32 field_84;            /* 0x84 */
    void *buffer_88;         /* 0x88 */
    struct SubItem *items;   /* 0x8C */
    u8 field_90;             /* 0x90 */
    u8 pad_91[3];
    s32 field_94;            /* 0x94 */
    s32 field_98;            /* 0x98 */
    u8 pad_9c[0x580];
    s32 field_61c;           /* 0x61C */
    s32 field_620;
    s32 field_624;
    s32 field_628;           /* 0x628 */
};

struct Param {
    s32 count0;              /* 0x00 */
    s32 count1;              /* 0x04 */
    f32 float0;              /* 0x08 */
    f32 float1;              /* 0x0C */
};

/*
 * Initializes an object's fields and allocates internal buffers based on input parameters.
 */
s32 skidmark_init(struct Obj *obj, const struct Param *param) {
    s32 i;
    s32 k;

    obj->count_78 = param->count0;
    obj->count_7c = param->count1;
    obj->field_80 = param->float0;
    obj->field_84 = param->float1;

    if (obj->count_78 % 2 != 0) {
        obj->count_78++;
    }

    if (obj->count_78 > 400) {
        obj->count_78 = 400;
    }

    if (obj->count_7c > 16) {
        obj->count_7c = 16;
    }

    obj->buffer_88 = heap_alloc(param->count0 * 0x30, 2, 0x40);
    obj->items = (struct SubItem *)heap_alloc(param->count1 * 0x1A, 2, 0x40);

    obj->field_70 = 0;
    obj->field_72 = 0;
    obj->field_74 = 0;
    obj->field_3c = 0.5f;
    obj->field_41 = 0;
    obj->field_40 = 0;
    obj->field_38 = 0;
    obj->field_48 = 0;
    obj->field_76 = 0;
    obj->field_77 = 0;
    obj->field_0 = 0;
    obj->field_34 = 0;
    obj->field_38 = 0;
    obj->field_31 = 2;
    obj->field_90 = 0;
    obj->field_628 = 0;
    obj->field_30 = 0;

    if (obj->items == NULL) {
        /* 0015E7D0..0015E7F0: if buffer_88 != NULL free it and return 0;
         * if buffer_88 == NULL fall through to finalize fields and return 1. */
        if (obj->buffer_88 != NULL) {
            heap_free(obj->buffer_88);
            obj->buffer_88 = NULL;
            return 0;
        }
    } else {
        for (i = 0; i < obj->count_7c; i++) {
            u8 *ptr = (u8 *)obj->items + i * 0x1A;
            *(s16 *)(ptr + 2) = -1;
            *(s16 *)(ptr + 0) = -1;
            *(u8 *)(ptr + 4) = 0;

            for (k = 0; k < 5; k++) {
                *(s16 *)(ptr + 8 + k * 4) = 0;
            }
        }
    }

    obj->field_98 = 0;
    obj->field_61c = -1;
    obj->field_94 = decal_pool_create();

    return 1;
}
