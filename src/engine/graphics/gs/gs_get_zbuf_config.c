#include "ps2types.h"

/* Returns the default GS ZBUF register value (ZBP=0x70, PSMZ=PSMZ16S 0x31). */
void *gs_get_zbuf_config(void)
{
    return (void *)0x31000070;
}
