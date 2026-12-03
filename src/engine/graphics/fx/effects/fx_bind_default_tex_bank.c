/* @orig func_00134C10 0x00134C10 */
#include "ps2types.h"

extern u32 tex_bank_get(s32 slot);
extern void fx_tex_table_bind_bank(u32 tex_bank);

/* Binds texture bank slot 0 to the FX renderer via func_0012EB50. */
void fx_bind_default_tex_bank(void)
{
    fx_tex_table_bind_bank(tex_bank_get(0));
}
