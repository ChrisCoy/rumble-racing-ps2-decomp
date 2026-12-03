/* @orig func_0012FFE0 0x0012FFE0 */
#include "ps2types.h"

typedef struct FxEmitterSimpleDesc {
    u32 _unk_00;
    u32 _unk_04;
    u32 flags;    /* 0x08 */
    s32 capacity; /* 0x0C */
    u32 rate;     /* 0x10 */
    u8  _pad_14[0x08];
    u32 _unk_1c;
    u32 _unk_20;
    u32 _unk_24;
    u8  _pad_28[0x18];
    u32 _unk_40;
    u8  _pad_44[0x0c];
    u32 scale_50; /* 0x50 */
    u8  _pad_54[0x1c];
    u32 _unk_70;
    u32 _unk_74;
    u32 _unk_78;
    u32 _unk_7c;
    u32 _unk_80;
} FxEmitterSimpleDesc;

/* Initializes a minimal FX emitter descriptor with default capacity 200 and flags 0x00200000. */
void fx_emitter_desc_init_simple(FxEmitterSimpleDesc *desc) {
    desc->_unk_00 = 0;
    desc->_unk_04 = 0;
    desc->flags = 0x00200000;
    desc->capacity = 200;
    desc->rate = 0;
    desc->_unk_1c = 0;
    desc->_unk_20 = 0;
    desc->_unk_24 = 0;
    desc->_unk_40 = 0;
    desc->_unk_70 = 0;
    desc->_unk_74 = 0;
    desc->_unk_78 = 0;
    desc->_unk_7c = 0;
    desc->_unk_80 = 0;
    desc->scale_50 = 0x3ff00000;
}
