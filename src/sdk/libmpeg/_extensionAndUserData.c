/* @orig func_001058E0 0x001058E0 */
#include "ps2types.h"

/* Function prototypes */
void _extensionAndUserData(void);
extern u32 _peepBit(s32);
extern void _flushBuf(s32);
extern u32 _nextBit(s32);
extern void _nextStartCode(void);

/* Jump table / function pointer table at 0x001DB548 (0x001E0000 - 0x4AB8) */
typedef void (*HandlerFunc)(void);
extern HandlerFunc D_001DB548[];

/**
 * _extensionAndUserData
 *
 * Processes extension and user data chunks from an MPEG/video bitstream parser.
 * Repeatedly inspects the next start code (0x1B5 = extension_start_code,
 * 0x1B2 = user_data_start_code) and dispatches extension IDs 0..10 via a jump table.
 */
void _extensionAndUserData(void)
{
    u32 code;

    _nextStartCode();

    while (1) {
        code = _peepBit(0x20);

        if (code == 0x1B5) {
            u32 extId;

            _flushBuf(0x20);
            extId = _nextBit(4);
            if (extId > 10) {
                extId = 0;
            }
            D_001DB548[extId]();
            _nextStartCode();
        } else if (code == 0x1B2) {
            _flushBuf(0x20);
            _nextStartCode();
        } else {
            break;
        }
    }
}
