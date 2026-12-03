/* @orig func_0010B980 0x0010B980 */
#include "ps2types.h"

struct SifCmdHandler {
    void *func;
    void *data;
};

extern struct SifCmdHandler *D_001F7524;
extern struct SifCmdHandler *D_001F752C;

/* sceSifAddCmdHandler: register a SIF command handler and user data for a command ID. */
void sceSifAddCmdHandler(s32 cmd_id, void *func, void *data) {
    struct SifCmdHandler *table;
    struct SifCmdHandler *entry;

    if (cmd_id >= 0) {
        table = D_001F752C;
    } else {
        table = D_001F7524;
    }

    entry = &table[cmd_id];
    entry->data = data;
    entry->func = func;
}
