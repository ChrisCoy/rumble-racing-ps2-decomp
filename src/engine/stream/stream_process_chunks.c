/* @orig func_001242A0 0x001242A0 */
#include "ps2types.h"
#include "engine/resource/res.h"

extern void res_ready_enqueue(u32 res_node); /* func_00123BE0 */
extern void util_mem_copy(u32 dest, void *src, u32 len); /* func_00120330 */
extern s32 res_node_alloc_from_stream(void *out_node, void *shdr); /* func_001239C0 */
extern void stream_buf_finish(void); /* func_00123B60 */
extern s32 stream_pump_queues(s32 dequeue_completed); /* func_00123C50 */
extern s32 res_lz_decompress(void *src, u32 dst, u32 dst_len); /* func_00123ED0 */
extern void stream_music_start(s32 arg0); /* func_001262C0 */
extern void stream_music_stop(void); /* func_001265F0 */
extern s32 audio_start_music_stream(void); /* func_001AC710 */
extern s32 audio_submit_vagb_chunk(void *chunk); /* func_001AC7D0 */
extern void audio_start_speech_stream(void); /* func_001ACAD0 */
extern void mpeg_on_stream_chunk(void *chunk); /* func_001B8730 */

#define STREAM_TAG_FILL  RES_FOURCC('F', 'I', 'L', 'L')
#define STREAM_TAG_PADD  RES_FOURCC('P', 'A', 'D', 'D')
#define STREAM_TAG_VAGB  RES_FOURCC('V', 'A', 'G', 'B')
#define STREAM_TAG_MPG2  RES_FOURCC('M', 'P', 'G', '2')
#define STREAM_TAG_VAGM  RES_FOURCC('V', 'A', 'G', 'M')
#define STREAM_TAG_CTRL  RES_FOURCC('C', 'T', 'R', 'L')
#define STREAM_TAG_SHOC  RES_FOURCC('S', 'H', 'O', 'C')
#define STREAM_TAG_SWVR  RES_FOURCC('S', 'W', 'V', 'R')

#define SHOC_SUB_SHDR    RES_FOURCC('S', 'H', 'D', 'R')
#define SHOC_SUB_SDAT    RES_FOURCC('S', 'D', 'A', 'T')
#define SHOC_SUB_RDAT    RES_FOURCC('R', 'd', 'a', 't')

typedef struct StreamSlot {
    u8 pad_00[8];
    u32 read_offset;      /* 0x08 */
    u8 pad_0C[4];         /* 0x0C */
    u8 paused;            /* 0x10 */
    u8 pad_11[3];
    u16 buf_counter;      /* 0x14 */
    u16 ctrl_limit;       /* 0x16 */
    u8 pad_18[4];
    u32 chunk_offset;     /* 0x1C */
    u32 chunk_len;        /* 0x20 */
    u32 total_size;       /* 0x24 */
    u32 block_index;      /* 0x28 */
    u8 pad_2C[0xAC];      /* total 0xD8 */
} StreamSlot;
_Static_assert(sizeof(StreamSlot) == 0xD8, "StreamSlot size");

typedef struct StreamBuffer {
    u8 pad_00[8];
    s32 cursor;           /* 0x08 */
    s32 chunk_count;      /* 0x0C */
    /* 0x40..0x603F: 0x6000-byte streamed chunk payload */
} StreamBuffer;

typedef struct ShocResNode {
    u8 *data;             /* 0x00 ResNode.data (pointer view preserves addu operand order) */
    u8 pad_04[0x20];
    u32 param2;           /* 0x24 ResNode.param2 (total payload size) */
} ShocResNode;
_Static_assert(__builtin_offsetof(ShocResNode, param2) == __builtin_offsetof(ResNode, param2), "ShocResNode.param2");

extern s32 D_001EF9DC;           /* -0x1d14($gp): active stream slot index */
extern StreamSlot D_001EF9E0[];  /* -0x1d10($gp): StreamSlot array (stride 0xD8) */
extern ShocResNode *D_001EFBA0;  /* -0x1b50($gp): ResNode currently being assembled from SHOC */
extern u32 D_001EFBA4;           /* -0x1b4c($gp): bytes written into D_001EFBA0->data so far */
extern StreamBuffer *D_001EFBAC; /* -0x1b44($gp): active stream buffer list head */
extern u8 D_001EF768;            /* -0x1f88($gp) */
extern s32 D_001EF760;           /* -0x1f90($gp) */
extern void *D_001EF660[];       /* -0x2090($gp): 64-entry VAGM ring A */
extern u8 D_001EF774;            /* -0x1f7c($gp) */
extern u32 D_001EF770;           /* -0x1f80($gp) */
extern s32 D_001EF880;           /* -0x1e70($gp) */
extern void *D_001EF780[];       /* -0x1f70($gp): 64-entry VAGM ring B */
extern u8 D_001EF9C4;            /* -0x1d2c($gp) */
extern u8 D_001EF9BC;            /* -0x1d34($gp) */
extern u32 D_001EF9B8;           /* -0x1d38($gp) */
extern s32 D_001EF9B4;           /* -0x1d3c($gp) */
extern s8 D_001F2145;            /* +0x0a55($gp) */

/**
 * stream_process_chunks - parse 0x6000-byte CD stream buffers into audio, video, and resource chunks.
 *
 * Called by res_loader_poll(1). Pumps stream queues, then walks every chunk inside each active
 * buffer (D_001EFBAC): FILL/PADD/SWVR (skip), VAGB (speech/SFX audio), MPG2 (FMV video),
 * VAGM (music audio rings), CTRL (stream geometry), and SHOC (SHDR allocates a ResNode via
 * res_node_alloc_from_stream; SDAT copies raw bytes; Rdat decompresses with res_lz_decompress;
 * when complete, pushes the ResNode via res_ready_enqueue).
 * @orig func_001242A0
 */
void stream_process_chunks(void) {
    StreamSlot *stream;
    StreamBuffer *buf;
    u32 *chunk;
    u32 magic;
    u32 chunk_size;

    if (stream_pump_queues(1) == 0) {
        return;
    }

    stream = &D_001EF9E0[D_001EF9DC];

    while (1) {
        buf = D_001EFBAC;
        if (buf == NULL) {
            return;
        }

        stream->buf_counter++;

        while (buf->cursor < 0x6000) {
            chunk = (u32 *)((u8 *)buf + 0x40 + buf->cursor);
            magic = chunk[0];
            chunk_size = chunk[1];

            if (magic == STREAM_TAG_FILL) {
                buf->cursor = 0x6000;
                continue;
            }

            if (magic == STREAM_TAG_PADD) {
                /* skip */
            } else if (magic == STREAM_TAG_VAGB) {
                D_001EF9C4 |= 1;
                if (audio_submit_vagb_chunk(chunk) != 0) {
                    buf->chunk_count++;
                    *chunk = (u32)buf;

                    if (((u16 *)chunk)[11] == ((u16 *)chunk)[10]) {
                        D_001EF9B8 = 0;
                        D_001EF9C4 = (D_001EF9C4 | 4) & ~0x40;
                        if (D_001EF9BC != 0) {
                            D_001EF9BC = 0;
                            D_001EF9C4 |= 8;
                        }
                        if (D_001F2145 != -1) {
                            if (D_001EF9B4 != 0) {
                                stream->paused = 1;
                                stream_music_start(1);
                            }
                        } else {
                            stream->paused = 1;
                            stream_music_start(1);
                        }
                    }
                }
            } else if (magic == STREAM_TAG_MPG2) {
                buf->chunk_count++;
                *chunk = (u32)buf;
                mpeg_on_stream_chunk(chunk);
            } else if (magic == STREAM_TAG_VAGM) {
                if (D_001EF768 != 0) {
                    if (D_001EF660[D_001EF760] == NULL) {
                        D_001EF660[D_001EF760] = chunk;
                        D_001EF760++;
                        if (D_001EF760 >= 0x40) {
                            D_001EF760 = 0;
                        }
                        buf->chunk_count++;
                        *chunk = (u32)buf;
                        if (D_001EF768 == 3) {
                            audio_start_speech_stream();
                            D_001EF768 = 1;
                        }
                    }
                } else {
                    if (D_001EF774 != 0 && D_001EF774 != 2 && D_001EF780[D_001EF880] == NULL) {
                        D_001EF780[D_001EF880] = chunk;
                        D_001EF880++;
                        if (D_001EF880 >= 0x40) {
                            D_001EF880 = 0;
                        }
                        buf->chunk_count++;
                        *chunk = (u32)buf;
                        if (D_001EF774 == 3) {
                            D_001EF770++;
                            if (D_001EF770 >= 2) {
                                if (audio_start_music_stream() == 0) {
                                    stream_music_stop();
                                } else {
                                    D_001EF774 = 1;
                                }
                            }
                        } else {
                            D_001EF774 = 1;
                        }

                        if (D_001EF774 != 0 && ((u16 *)chunk)[11] + 1 == ((u16 *)chunk)[10] && stream->paused == 1) {
                            stream->read_offset = stream->chunk_len + stream->total_size + stream->block_index * 0x6000;
                            stream->paused = 0;
                        }
                    }
                }
            } else if (magic == STREAM_TAG_CTRL) {
                if (stream->ctrl_limit == 0xFFFF) {
                    stream->ctrl_limit = (u16)(chunk[5] / 0x6000);
                    stream->chunk_offset = chunk[3];
                    stream->chunk_len = chunk[4];
                    stream->total_size = chunk[5];
                }
            } else if (magic == STREAM_TAG_SHOC) {
                u32 sub_type = chunk[4];
                if (sub_type == SHOC_SUB_SHDR) {
                    if (res_node_alloc_from_stream(&D_001EFBA0, chunk) != 0) {
                        return;
                    }
                } else if (sub_type == SHOC_SUB_SDAT) {
                    u32 copy_size = chunk_size - 0x14;
                    buf->cursor += 0x14;
                    if (D_001EFBA0 != NULL) {
                        u32 rem = D_001EFBA0->param2 - D_001EFBA4;
                        u32 to_copy = copy_size;
                        if (D_001EFBA0->param2 < D_001EFBA4 + copy_size) {
                            to_copy = rem;
                        }
                        util_mem_copy((u32)D_001EFBA0->data + D_001EFBA4, &chunk[5], to_copy);
                        D_001EFBA4 += to_copy;
                        if (D_001EFBA4 == D_001EFBA0->param2) {
                            res_ready_enqueue((u32)D_001EFBA0);
                            D_001EFBA0 = NULL;
                        }
                    }
                    chunk_size = copy_size;
                } else if (sub_type == SHOC_SUB_RDAT) {
                    u32 copy_size = chunk_size - 0x14;
                    buf->cursor += 0x14;
                    if (D_001EFBA0 != NULL) {
                        u32 processed = res_lz_decompress(&chunk[6], (u32)D_001EFBA0->data + D_001EFBA4, chunk[5]);
                        D_001EFBA4 += processed;
                        if (D_001EFBA4 == D_001EFBA0->param2) {
                            res_ready_enqueue((u32)D_001EFBA0);
                            D_001EFBA0 = NULL;
                        }
                    }
                    chunk_size = copy_size;
                }
            } else if (magic == STREAM_TAG_SWVR) {
                /* skip */
            }

            buf->cursor += chunk_size;
        }

        stream_buf_finish();
        stream_pump_queues(0);
    }
}
