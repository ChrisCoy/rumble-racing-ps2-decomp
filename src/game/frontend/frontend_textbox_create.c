/* @orig func_00187240 0x00187240 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern u32 ui_string_get(u32); /* func_001A75A0 */
extern u32 heap_alloc(u32 size, s32 mode, u32 alignment); /* func_00120E60 */
extern void frontend_textbox_layout_line(void *, s32, u32); /* func_00187340 */

/*
 * Global array referenced via $gp + 0x13b0 (at address 0x001F2AA0)
 */
extern u32 D_001F2AA0[];

struct InputSource {
    u32 id;       /* 0x00 */
    s16 field_04; /* 0x04 */
    s16 field_06; /* 0x06 */
    s16 field_08; /* 0x08 */
    s16 field_0a; /* 0x0a */
    s32 count;    /* 0x0c */
    s32 type;     /* 0x10 */
    s8 field_14;  /* 0x14 */
    s8 field_15;  /* 0x15 */
    s8 field_16;  /* 0x16 */
    s8 field_17;  /* 0x17 */
    s8 field_18;  /* 0x18 */
    s8 field_19;  /* 0x19 */
    s8 field_1a;  /* 0x1a */
    s8 field_1b;  /* 0x1b */
    s8 field_1c;  /* 0x1c */
};

struct OutputDest {
    u32 field_00;    /* 0x00 */
    u16 param_a2;    /* 0x04 */
    u16 param_a3;    /* 0x06 */
    u32 table_val;   /* 0x08 */
    void *buffer;    /* 0x0c */
    u16 pad_10;      /* 0x10 */
    u16 pad_12;      /* 0x12 */
    s16 field_14;    /* 0x14 */
    s16 field_16;    /* 0x16 */
    s8 field_18;     /* 0x18 */
    s8 field_19;     /* 0x19 */
    u8 pad_1a;       /* 0x1a */
    u8 pad_1b;       /* 0x1b */
    s8 field_1c;     /* 0x1c */
    u8 field_1d;     /* 0x1d */
};

/*
 * Initializes an output structure and populates child elements
 * based on the provided input source specification.
 */
void frontend_textbox_create(struct OutputDest *dst, const struct InputSource *src, u16 param_a2, u16 param_a3) {
    s32 count;

    dst->field_00 = ui_string_get(src->id);
    dst->table_val = D_001F2AA0[src->type];
    dst->buffer = 0;

    count = src->count;
    if (count > 0) {
        dst->buffer = (void *)heap_alloc((u32)count * 8, 2, 0);
        while (count > 0) {
            u32 sub_res;
            count--;
            sub_res = ui_string_get(src->id + count + 1);
            frontend_textbox_layout_line(dst, count, sub_res);
        }
    }

    dst->param_a2 = param_a2;
    dst->param_a3 = param_a3;
    dst->field_14 = src->field_04;
    dst->field_16 = src->field_08;
    dst->field_18 = src->field_14;
    dst->field_19 = src->field_18;
    dst->field_1c = src->field_1c;
    dst->field_1d = 0;
}
