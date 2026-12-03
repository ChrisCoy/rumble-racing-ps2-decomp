#ifndef READABLE_AUDIO_3D_H
#define READABLE_AUDIO_3D_H

#include "ps2types.h"

/*
 * Audio 3D looping channel pool (0x001AD840..0x001ADC10).
 * 64 slots at D_001F3210 ($gp+0x1B20), active list at D_001F31F0 ($gp+0x1B00),
 * free list at D_001F3200 ($gp+0x1B10).
 *
 * Types only: headers under include/ are not alias-mapped by
 * ps2tr/names.py, so extern declarations stay in each .c file.
 */

#define AUDIO_3D_MAX_CHANNELS  64

#define AUDIO_3D_OP_START      0
#define AUDIO_3D_OP_UPDATE     1
#define AUDIO_3D_OP_STOP       2

typedef struct AudioChNode {
    s32                 id;      /* +0x00 */
    u16                 unk_04;  /* +0x04 */
    u8                  slot;    /* +0x06: 0..63 channel index */
    u8                  active;  /* +0x07: 1 when playing, 0 when free */
    struct AudioChNode *next;    /* +0x08 */
    struct AudioChNode *prev;    /* +0x0C */
} AudioChNode;

typedef struct AudioChList {
    AudioChNode *head;   /* +0x00 */
    AudioChNode *tail;   /* +0x04 */
    s32          count;  /* +0x08 */
} AudioChList;

_Static_assert(sizeof(AudioChNode) == 0x10, "AudioChNode size");
_Static_assert(__builtin_offsetof(AudioChNode, slot) == 0x06, "AudioChNode.slot");
_Static_assert(__builtin_offsetof(AudioChNode, active) == 0x07, "AudioChNode.active");
_Static_assert(__builtin_offsetof(AudioChNode, next) == 0x08, "AudioChNode.next");
_Static_assert(__builtin_offsetof(AudioChNode, prev) == 0x0C, "AudioChNode.prev");

_Static_assert(sizeof(AudioChList) == 0x0C, "AudioChList size");
_Static_assert(__builtin_offsetof(AudioChList, tail) == 0x04, "AudioChList.tail");
_Static_assert(__builtin_offsetof(AudioChList, count) == 0x08, "AudioChList.count");

#endif /* READABLE_AUDIO_3D_H */
