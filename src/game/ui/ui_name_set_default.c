/* @orig func_001A4E60 0x001A4E60 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern u64 ui_string_get(s32 id);
extern void strcpy(u8 *dest, u64 val);

/*
 * Global variables / data
 */
extern u8 D_002287CC[]; /* 0x0022864E + 0x17E */
extern u8 D_002287AD[];

/*
 * Resolves a message/resource ID based on the input index (special-casing
 * -2, -1, and default index + 0x85c) and transfers the retrieved resource
 * to the destination buffer at (GP32(0x120c) + 0x9ef).
 */
/**
 * ui_name_set_default - copy a predefined name string into the name buffer at gp[0x120C] + 0x9EF: index -2 = string 0x83E,
 * -1 = a string chosen by counting used entries of the table at 0x2287CC (14-byte entries, up to 12) plus 0x847 (+1 when a
 * flag in the gp-relative table is 1), otherwise string index + 0x85C. Callers: 0018B3B0, 0019AE10.
 * @orig func_001A4E60
 */
void ui_name_set_default(s32 index)
{
    s32 id;

    if (index == -2) {
        id = 0x83e;
    } else if (index == -1) {
        s32 count = 1;
        u8 *ptr = &D_002287CC[0];

        do {
            if (*ptr == 0) {
                break;
            }
            count++;
            ptr += 0xe;
        } while (count < 0xd);

        id = count + 0x847;
        if (((u8 *)GP32(-0x5b2c))[(s32)&D_002287AD[0] + ((s32)GP32(-0x5b30) << 1)] == 1) {
            id++;
        }
    } else {
        id = index + 0x85c;
    }

    strcpy((u8 *)GP32(0x120c) + 0x9ef, ui_string_get(id));
}
