/* @orig func_00164490 0x00164490 */
#include "ps2types.h"

typedef struct TexTableFlag {
    u8 pad_00[8];
    u8 flag;              /* 0x08 */
} TexTableFlag;

extern TexTableFlag *D_001eac04; /* lowercase symbol kept for exact relocation match */

/**
 * tex_table_set_flag - set the flag byte at offset +8 of the active texture table.
 *
 * Caller: tex_table_init.
 * @orig func_00164490
 */
void tex_table_set_flag(u8 value) {
    D_001eac04->flag = value;
}
