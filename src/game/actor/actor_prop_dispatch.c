/* @orig func_001BDB80 0x001BDB80 */
#include "ps2types.h"

/* Forward declarations of unknown callees */
extern void heap_free(u32);
extern void actor_prop_activate_phys(void *);
extern void actor_prop_on_destroy(void *);
extern s32  actor_base_dispatch(u32 cmd, void *obj, void *arg3, s32 flag);
extern u32  actor_prop_init(void *, u32, u32);

/*
 * func_001BDB80:
 * Message/event dispatcher for an entity/state object. Handles events 0..8
 * including lifetime management, timing updates, callbacks, and forwarding
 * unhandled events to func_0016D0A0.
 */
u32 actor_prop_dispatch(u32 event, u8 *obj, u32 arg2, u32 arg3) {
    volatile u8 frame_pad[32];   /* GCC frame 0x30 -> 0x50 like the original (callees read stale stack) */
    frame_pad[0] = 0;
    switch (event & 0xFF) {
    case 1:
        return 0x120;

    case 2:
        return actor_prop_init(obj, arg2, arg3);

    case 3: {
        u8 *sub = *(u8 **)(obj + 0xA8);
        if (sub != NULL) {
            u8 *target = *(u8 **)(sub + 0x14);
            u32 param = *(u32 *)(sub + 0x30);
            void (*cb)(u8 *, u32) = *(void (**)(u8 *, u32))(target + 8);
            cb(target, param);
            return 0;
        }
        break;
    }

    case 4:
        actor_prop_on_destroy(obj);
        *(u32 *)(obj + 0xF8) = 0;
        break;

    case 5: {
        u8 *p10c = *(u8 **)(obj + 0x10C);
        if (p10c != NULL) {
            *(u32 *)(p10c + 0x68) |= 0x10000000;
            *(u32 *)(obj + 0x10C) = 0;
        }
        p10c = *(u8 **)(obj + 0x110);
        if (p10c != NULL) {
            *(u32 *)(p10c + 0xC) |= 0x20000000;
            *(u32 *)(obj + 0x110) = 0;
        }
        if ((*(u32 *)(obj + 0xF0) & 0x80000000) != 0) {
            heap_free(*(u32 *)(obj + 0x80));
        }
        break;
    }

    case 6: {
        u8 *sub = *(u8 **)(obj + 0xA8);
        if (sub == NULL) {
            f32 f = *(f32 *)(obj + 0xF4);
            if (f != 0.0f) {
                f -= (f32)arg2 / 1200.0f;
                if (f <= 0.0f) {
                    *(s16 *)(obj + 0xC4) = -1;
                    *(u32 *)(obj + 0xD4) &= ~0x04000004;
                    *(f32 *)(obj + 0xF4) = 0.0f;
                } else {
                    *(f32 *)(obj + 0xF4) = f;
                }
            }
        } else {
            f32 dt = (f32)(s32)arg2 / 1200.0f;
            f32 f = *(f32 *)(obj + 0xF4) - dt;
            if (f < 0.0f) {
                *(f32 *)(obj + 0xF4) = 0.0f;
            } else {
                *(f32 *)(obj + 0xF4) = f;
            }

            u32 (*cb8)(u8 *, f32) = *(u32 (**)(u8 *, f32))(sub + 8);
            if (cb8(sub, dt) == 0) {
                u8 *cur_sub = *(u8 **)(obj + 0xA8);
                if ((*(u32 *)(cur_sub + 0x1C) & 0x08000000) == 0 || *(f32 *)(obj + 0xF4) > 0.0f) {
                    goto case6_done;
                }
                *(f32 *)(obj + 0xF4) = *(f32 *)(cur_sub + 0x34);
            }

            sub = *(u8 **)(obj + 0xA8);
            if ((*(u32 *)(sub + 0x38) & 0x80000000) == 0) {
                *(u32 *)(obj + 0xD4) &= ~8;
            }

            void (*cb4)(u8 *) = *(void (**)(u8 *))(sub + 4);
            cb4(sub);
            *(u32 *)(obj + 0xA8) = 0;
            *(u32 *)(obj + 0x88) &= ~0x20;

            u8 *p = *(u8 **)(obj + 0x10C);
            if (p != NULL) {
                *(u32 *)(p + 0x68) |= 0x10000000;
                *(u32 *)(obj + 0x10C) = 0;
            }
            p = *(u8 **)(obj + 0x110);
            if (p != NULL) {
                *(u32 *)(p + 0xC) |= 0x20000000;
                *(u32 *)(obj + 0x110) = 0;
            }
        }

    case6_done:
        if (*(s32 *)(obj + 0xB0) <= 0 || *(s16 *)(obj + 0xC4) >= 0) {
            *(u32 *)(obj + 0xF8) = 0;
        }
        return 0;
    }

    case 8: {
        *(u32 *)(obj + 0xF8) = arg2;
        if (*(s32 *)(obj + 0xFC) < 0) {
            return actor_base_dispatch(event, obj, (void *)arg2, (s32)arg3);
        }

        u8 *f8 = *(u8 **)(obj + 0xF8);
        if (f8 != NULL) {
            u8 *sub = *(u8 **)(f8 + 0xA8);
            if (sub != NULL && (*(u32 *)(sub + 0x1C) & 0x08000000) != 0) {
                break;
            }
        }

        if (*(u32 *)(obj + 0xA8) == 0) {
            if (*(s16 *)(obj + 0xC4) >= 0 || (*(u32 *)(obj + 0xD4) & 4) != 0) {
                actor_prop_activate_phys(obj);
            }
        }
        *(f32 *)(obj + 0xF4) = 0.5f;
        break;
    }

    default:
        break;
    }

    return actor_base_dispatch(event, obj, (void *)arg2, (s32)arg3);
}
