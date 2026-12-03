/* @orig func_001A4F50 0x001A4F50 */
#include "ps2types.h"

/*
 * Checks if param matches a set of pre-defined strings/tokens retrieved by ID.
 * Returns 1 if any match succeeds (or callee returns 0), 0 otherwise.
 */

extern void *ui_string_get(s32 id);
extern s32 strcmp(void *param_1, void *param_2);

/**
 * ui_name_is_reserved - 1 when `param_1` equals one of the predefined name strings (string ids 0x83E, 0x848..0x855 and
 * 0x85C..0x87F, the same ranges ui_name_set_default copies from), else 0. Caller: 0018B3B0.
 * @orig func_001A4F50
 */
s32 ui_name_is_reserved(void *param_1) {
    s32 i;
    void *str;

    str = ui_string_get(0x83E);
    if (strcmp(param_1, str) == 0) {
        return 1;
    }

    for (i = 0; i < 0xE; i++) {
        str = ui_string_get(i + 0x848);
        if (strcmp(param_1, str) == 0) {
            return 1;
        }
    }

    for (i = 0; i < 0x24; i++) {
        str = ui_string_get(i + 0x85C);
        if (strcmp(param_1, str) == 0) {
            return 1;
        }
    }

    return 0;
}
