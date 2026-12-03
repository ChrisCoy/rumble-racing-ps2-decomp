#include "ps2types.h"

/* Registers the CD-ROM async read-completion callback at D_001EF044 ($gp-0x26AC). */
void cdrom_set_callback(u32 callback_fn)
{
    GP32(-0x26ac) = callback_fn;
}
