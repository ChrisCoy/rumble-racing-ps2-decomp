/* @orig func_00107EF0 0x00107EF0 */
#include "ps2types.h"

extern void sprintf(char *buf, const char *fmt, ...);
extern void _Error(const char *msg);

/*
 * func_00107EF0 (original name: _Error1)
 * Formats an error string into a 256-byte stack buffer and passes it to func_00107F20.
 */
void _Error1(const char *fmt, const char *arg) {
    char buffer[256];

    sprintf(buffer, fmt, arg);
    _Error(buffer);
}
