/* @orig func_001278E0 0x001278E0 */
#include "ps2types.h"

extern void spawner_handle_cmd(void *spawner, s32 cmd, s32 param);

typedef struct SpawnerIdDesc {
    u8  _pad_00[0x2C];
    s32 spawner_id;
} SpawnerIdDesc;

typedef struct SpawnerIdNode {
    u8             _pad_00[0x04];
    SpawnerIdDesc *desc;
} SpawnerIdNode;

typedef struct SpawnerList {
    s32            count;
    SpawnerIdNode *items[];
} SpawnerList;

extern SpawnerList *D_001F0188;

/* Finds the spawner with matching spawner_id and dispatches (cmd, param) to spawner_handle_cmd. */
void spawner_send_cmd_by_id(s32 spawner_id, s32 cmd, s32 param)
{
    SpawnerList *list = D_001F0188;
    s32 count = list->count;
    SpawnerIdNode **cur = list->items;

    while (count > 0) {
        SpawnerIdNode *spawner = *cur;
        if (spawner->desc->spawner_id == spawner_id) {
            spawner_handle_cmd(spawner, cmd, param);
            return;
        }
        cur++;
        count--;
    }
}
