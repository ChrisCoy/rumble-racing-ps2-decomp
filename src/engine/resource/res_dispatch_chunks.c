/* @orig func_00124A00 0x00124A00 */
#include "ps2types.h"
#include "engine/resource/res.h"

extern void heap_free(void *a0); /* func_00121230 */
extern void RR_HandleRLst(void *a0); /* func_001234B0 */
extern void *res_loader_poll(s32 a0); /* func_001248C0 */
extern void RR_HandleCtos(void *a0); /* func_00125A10 */
extern void RR_HandleCfun(void *a0); /* func_001272E0 */
extern void RR_HandleCsac(void *a0); /* func_00127550 */
extern void RR_HandleSfn(void *a0); /* func_0012B920 */
extern void RR_HandleGmd(void *a0); /* func_00160DA0 */
extern void RR_HandleObf(void *a0); /* func_00160DE0 */
extern void RR_HandleTxf(void *a0); /* func_001644F0 */
extern void RR_HandleO3d(void *a0); /* func_0016A0E0 */
extern void RR_HandleO3da(void *a0); /* func_0016A2A0 */
extern void RR_HandleCact(void *a0); /* func_0016C3A0 */
extern void RR_HandleRPNS(void *a0); /* func_0016C590 */
extern void RR_HandleCnet(void *a0); /* func_0017E080 */
extern s32 frontend_preview_bind_tex_slot(void); /* func_001A6E00 */
extern void RR_HandleBimg(u32 bimg); /* func_001A7250 */
extern void RR_HandleMask(void *a0); /* func_001A7270 */
extern void RR_HandleLimg(u32 val); /* func_001A7290 */
extern void RR_HandleTimg(u32 timg); /* func_001A72B0 */
extern void RR_HandleCimg(u32 cimg); /* func_001A72D0 */
extern void RR_HandleGimg(u32 gimg); /* func_001A72F0 */
extern void RR_HandleCarI(u32 car); /* func_001A7310 */
extern void RR_HandleMclc(u32 *param); /* func_001A7330 */
extern void RR_HandleTxf2(void *packet); /* func_001A7340 */
extern void RR_HandleRleD(void *a0); /* func_001A7370 */
extern void RR_HandleTxtR(void *a0); /* func_001A73E0 */
extern void RR_HandleIco(void *info); /* func_001A7560 */
extern void RR_HandleAudioBank(void *a0); /* func_001ABB80 */

/* gp-relative state of the resource dispatcher */
#define RES_PENDING_HEAD  GP32(-0x1d20)  /* oldest completed node */
#define RES_PENDING_TAIL  GP32(-0x1d24)  /* newest completed node */
#define RES_RELOC_BASE    GP32(0xae4)    /* g_res_reloc_base (g_res_reloc_base): set by RR_HandleRPNS, added to the three reloc addresses of every node */

/* Link fields of a node held as a plain address (an integer view keeps GCC from caching &node->next the way a typed view would). */
#define NODE_NEXT(n) (*(u32 *)((n) + 0xc))
#define NODE_PREV(n) (*(u32 *)((n) + 0x10))

/**
 * res_dispatch_chunks - hand every completed resource load to the handler of its tag.
 *
 * 1. Drain: res_loader_poll(1) then res_loader_poll(0) until it returns 0; each node is appended to the pending list
 *    (RES_PENDING_HEAD / RES_PENDING_TAIL, links in ResNode.next / .prev).
 * 2. Walk the pending list. While gp+0xAF4 == 4 and gp+0xACE == 0 nothing is dispatched (the node stays queued). Otherwise the node
 *    is unlinked, its three reloc addresses are moved by RES_RELOC_BASE and it is dispatched on node->tag (RES_TAG_*):
 *    images (Gimg Cimg Timg Limg Mask Bimg ico RleD TxtR txf txf2), models (gmd obf o3d o3da), audio banks (Cvkb Cvkh Cshd Ceng),
 *    scripts / objects (Ctos Cfun Csac Cact RPNS Cnet McIc CarI sfn), and a few control tags: Cctr (param 1 -> gp+0xAF4 = 4,
 *    param 0 -> 2), RLst, rscE (param -> gp+0xA68, gp+0xA60 = -1, gp+0xA6C += 1), rscB (param -> gp+0xA64). Unknown tags and
 *    the consumed control nodes are heap_free'd.
 * 'txf' nodes with param >= 10000 pick their slot from gp state: from func_001A6E00 when gp+0xACE is set (freed when it fails),
 * else from the table at gp+0xA70 indexed by gp+0xA6C; gp-0x14A0 is set around RR_HandleTxf for that case.
 * 5 callers (125D30, 165B50, 1670A0, 183B50, 1B7B70).
 * @orig func_00124A00
 */
void res_dispatch_chunks(void) {
    u32 node = (u32)res_loader_poll(1);
    u32 cur;
    u32 next;
    while (node != 0) {
        NODE_NEXT(node) = 0;
        NODE_PREV(node) = 0;
        if (RES_PENDING_TAIL != 0) {
            NODE_NEXT(RES_PENDING_TAIL) = node;
            NODE_PREV(node) = RES_PENDING_TAIL;
            RES_PENDING_TAIL = node;
        } else {
            RES_PENDING_HEAD = node;
            RES_PENDING_TAIL = node;
        }
        node = (u32)res_loader_poll(0);
    }
    cur = RES_PENDING_HEAD;
    while (cur != 0) {
        u32 tag;
        next = NODE_NEXT(cur);
        if (GP8(0xaf4) == 4 && GP8(0xace) == 0) {
            cur = next;
            continue;
        }
        if (NODE_PREV(cur) != 0) {
            NODE_NEXT(NODE_PREV(cur)) = next;
        } else {
            RES_PENDING_HEAD = next;
            if (next != 0) {
                NODE_PREV(next) = 0;
            }
        }
        if (NODE_NEXT(cur) != 0) {
            NODE_PREV(NODE_NEXT(cur)) = NODE_PREV(cur);
        } else {
            RES_PENDING_TAIL = NODE_PREV(cur);
            if (RES_PENDING_TAIL != 0) {
                NODE_NEXT(RES_PENDING_TAIL) = 0;
            }
        }

        ((ResNode *)cur)->reloc[0] += RES_RELOC_BASE;
        ((ResNode *)cur)->reloc[1] += RES_RELOC_BASE;
        ((ResNode *)cur)->reloc[2] += RES_RELOC_BASE;

        tag = ((ResNode *)cur)->tag;
        if (tag == RES_TAG_ICO) {
            RR_HandleIco((void *)cur);
        } else if (tag == RES_TAG_TXTR) {
            RR_HandleTxtR((void *)cur);
        } else if (tag == RES_TAG_RLED) {
            RR_HandleRleD((void *)cur);
        } else if (tag == RES_TAG_MCIC) {
            RR_HandleMclc((u32 *)cur);
        } else if (tag == RES_TAG_GIMG) {
            RR_HandleGimg((u32)cur);
        } else if (tag == RES_TAG_CARI) {
            RR_HandleCarI((u32)cur);
        } else if (tag == RES_TAG_CIMG) {
            RR_HandleCimg((u32)cur);
        } else if (tag == RES_TAG_TIMG) {
            RR_HandleTimg((u32)cur);
        } else if (tag == RES_TAG_LIMG) {
            RR_HandleLimg((u32)cur);
        } else if (tag == RES_TAG_MASK) {
            RR_HandleMask((void *)cur);
        } else if (tag == RES_TAG_BIMG) {
            RR_HandleBimg((u32)cur);
        } else if (tag == RES_TAG_TXF2) {
            RR_HandleTxf2((void *)cur);
        } else if (tag == RES_TAG_CVKB || tag == RES_TAG_CVKH || tag == RES_TAG_CSHD || tag == RES_TAG_CENG) {
            RR_HandleAudioBank((void *)cur);
        } else if (tag == RES_TAG_CNET) {
            RR_HandleCnet((void *)cur);
        } else if (tag == RES_TAG_SFN) {
            RR_HandleSfn((void *)cur);
        } else if (tag == RES_TAG_GMD) {
            RR_HandleGmd((void *)cur);
        } else if (tag == RES_TAG_OBF) {
            RR_HandleObf((void *)cur);
        } else if (tag == RES_TAG_TXF) {
            if (((ResNode *)cur)->param < 10000) {
                RR_HandleTxf((void *)cur);
            } else if (GP8(0xace) != 0) {
                s32 r;
                GP8(-0x14a0) = 0;
                r = frontend_preview_bind_tex_slot();
                if (r >= 0) {
                    ((ResNode *)cur)->param = r + 2;
                    RR_HandleTxf((void *)cur);
                } else {
                    heap_free((void *)cur);
                }
            } else {
                u8 idx = *(u8 *)(ps2_gp + 0xa70 + GP32(0xa6c));
                ((ResNode *)cur)->param = idx + 2;
                idx = *(u8 *)(ps2_gp + 0xa70 + GP32(0xa6c));
                if (*(u8 *)(ps2_gp + 0xa80 + (idx << 3) + 7) & 4) {
                    GP8(-0x14a0) = 1;
                }
                RR_HandleTxf((void *)cur);
                GP8(-0x14a0) = 0;
            }
        } else if (tag == RES_TAG_CTOS) {
            RR_HandleCtos((void *)cur);
        } else if (tag == RES_TAG_CFUN) {
            RR_HandleCfun((void *)cur);
        } else if (tag == RES_TAG_CSAC) {
            RR_HandleCsac((void *)cur);
        } else if (tag == RES_TAG_RPNS) {
            RR_HandleRPNS((void *)cur);
        } else if (tag == RES_TAG_CACT) {
            RR_HandleCact((void *)cur);
        } else if (tag == RES_TAG_O3DA) {
            RR_HandleO3da((void *)cur);
        } else if (tag == RES_TAG_O3D) {
            RR_HandleO3d((void *)cur);
        } else if (tag == RES_TAG_CCTR) {
            if ((s32)((ResNode *)cur)->param == 1) {
                GP8(0xaf4) = 4;
            } else if ((s32)((ResNode *)cur)->param == 0) {
                GP8(0xaf4) = 2;
            }
            heap_free((void *)cur);
        } else if (tag == RES_TAG_RLST) {
            RR_HandleRLst((void *)cur);
        } else if (tag == RES_TAG_RSCE) {
            GP32(0xa68) = ((ResNode *)cur)->param;
            GP32(0xa60) = 0xffffffff;
            GP32(0xa6c) = GP32(0xa6c) + 1;
            heap_free((void *)cur);
        } else if (tag == RES_TAG_RSCB) {
            GP32(0xa64) = ((ResNode *)cur)->param;
            heap_free((void *)cur);
        } else {
            heap_free((void *)cur);
        }
        cur = next;
    }
}
