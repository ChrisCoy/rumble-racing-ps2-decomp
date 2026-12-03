#include "ps2types.h"
#include "engine/audio/audio_3d.h"

/* Resets a doubly-linked AudioChList header to empty. */
void audio_ch_list_init(AudioChList *list)
{
    list->head = NULL;
    list->tail = NULL;
    list->count = 0;
}
