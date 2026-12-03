/* @orig func_001268A0 0x001268A0 */
#include "ps2types.h"

typedef struct ScriptVarTable {
    u8    _pad_00[0x44];
    void *var_block_a; /* 0x44 */
    void *var_block_b; /* 0x48 */
    void *var_block_c; /* 0x4C */
    void *var_block_d; /* 0x50 */
} ScriptVarTable;

extern ScriptVarTable *D_00000AD0;
extern u8 D_00000BC8[];
extern u8 D_00000AF0[];
extern u8 D_00000AEC[];
extern u8 D_00000AE8[];

/* Binds the four global script variable blocks into the script VM context. */
void script_bind_vars(void) {
    D_00000AD0->var_block_a = D_00000BC8;
    D_00000AD0->var_block_b = D_00000AF0;
    D_00000AD0->var_block_c = D_00000AEC;
    D_00000AD0->var_block_d = D_00000AE8;
}
