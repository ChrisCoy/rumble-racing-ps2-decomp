/* @orig func_0010A678 0x0010A678 */
#include "ps2types.h"

extern void Deci2Call(s32 code, const char **arg);

/* kputs: outputs a string via DECI2 call 0x10. */
void kputs(const char *str) {
    const char *arg = str;
    Deci2Call(0x10, &arg);
}
