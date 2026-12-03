/* @orig func_001C3060 0x001C3060 */
#include "ps2types.h"

extern s8 D_00245434; /* current memory card status code */

/* Returns the current memory card status byte. */
s8 memcard_get_status(void) {
    return D_00245434;
}
