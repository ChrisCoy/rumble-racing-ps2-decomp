#include "ps2types.h"
#include "engine/audio/audio_3d.h"

/* Unlinks `node` from doubly-linked `list` and decrements `list->count`. */
void audio_ch_list_remove(AudioChList *list, AudioChNode *node)
{
    if (list->count != 0 && node != NULL) {
        if (node == list->tail) {
            if (node->prev != NULL) {
                list->tail = node->prev;
                node->prev->next = NULL;
            } else {
                list->tail = NULL;
                list->head = NULL;
            }
        } else if (node == list->head) {
            if (node->next != NULL) {
                list->head = node->next;
                node->next->prev = NULL;
            } else {
                list->tail = NULL;
                list->head = NULL;
            }
        } else {
            node->prev->next = node->next;
            node->next->prev = node->prev;
        }
        list->count--;
    }
}
