#include "ps2types.h"
#include "engine/audio/audio_3d.h"

/* Appends `node` to the tail of `list` and increments `list->count`. */
void audio_ch_list_append(AudioChList *list, AudioChNode *node)
{
    if (list->count == 0) {
        list->head = node;
    } else {
        list->tail->next = node;
    }

    node->prev = list->tail;
    node->next = NULL;
    list->tail = node;
    list->count = list->count + 1;
}
