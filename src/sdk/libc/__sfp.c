/* @orig func_00117C98 0x00117C98 */
#include "ps2types.h"

/*
 * Standard C library / newlib / Metrowerks __sfp (stdio FILE pool allocation).
 * Allocates a FILE (__sFILE) structure from the reentrant context (struct _reent).
 * If no free slots exist in the current glued chain of buffers, extends the chain
 * via func_00117C28 (__sfp_extend / __sfmoreglue).
 */

struct __sFILE {
    u8  *_p;          /* 0x00: current position */
    s32  _r;          /* 0x04: read space left */
    s32  _w;          /* 0x08: write space left */
    s16  _flags;      /* 0x0c: signed status flags (0: free, 1: in-use, etc.) */
    s16  _file;       /* 0x0e: fileno (-1) */
    void *_bf_base;   /* 0x10 */
    s32  _bf_size;    /* 0x14 */
    s32  _lbfsize;    /* 0x18 */
    u8   _pad1[0x14]; /* 0x1c .. 0x2f */
    void *_cookie;    /* 0x30 */
    void *_read;      /* 0x34 */
    u8   _pad2[0xc];  /* 0x38 .. 0x43 */
    void *_ub_base;   /* 0x44 */
    s32  _ub_size;    /* 0x48 */
    u8   _pad3[0x8];  /* 0x4c .. 0x53 */
    struct _reent *_data; /* 0x54: owner reent */
    /* sizeof(__sFILE) == 0x58 (88 bytes) */
};

struct _glue {
    struct _glue   *next;  /* 0x00 */
    s32             niobs; /* 0x04 */
    struct __sFILE *iobs;  /* 0x08 */
};

struct _reent {
    s32           _errno;     /* 0x00 */
    u8            _pad0[0x34];/* 0x04 .. 0x37 */
    void         *_cleanup;   /* 0x38 */
    u8            _pad1[0x19c]; /* 0x3c .. 0x1d7 */
    struct _glue  _sglue;     /* 0x1d8 */
};

/* Forward declarations */
extern void __sinit(struct _reent *ptr);
extern struct _glue *__sfmoreglue(struct _reent *ptr, s32 count);

struct __sFILE *__sfp(struct _reent *ptr) {
    struct _glue *g;
    struct __sFILE *fp;
    s32 count;

    g = &ptr->_sglue;
    if (ptr->_cleanup == NULL) {
        __sinit(ptr);
    }

    for (;;) {
        count = g->niobs;
        fp = g->iobs;
        while (--count >= 0) {
            if (fp->_flags == 0) {
                fp->_flags = 1;
                fp->_file = -1;
                fp->_data = ptr;
                fp->_p = NULL;
                fp->_r = 0;
                fp->_w = 0;
                fp->_bf_base = NULL;
                fp->_bf_size = 0;
                fp->_lbfsize = 0;
                fp->_cookie = NULL;
                fp->_read = NULL;
                fp->_ub_base = NULL;
                fp->_ub_size = 0;
                return fp;
            }
            fp++;
        }

        if (g->next == NULL) {
            g->next = __sfmoreglue(ptr, 4);
            if (g->next == NULL) {
                ptr->_errno = 12; /* ENOMEM */
                return NULL;
            }
        }
        g = g->next;
    }
}
