/* @orig func_00183190 0x00183190 */
#include "ps2types.h"

extern void ui_sprite_slots_clear(s32);
extern void ui_select_bimg(s32);
extern void pad_stop_all_vibration(void);
extern void stream_speech_abort(void);
extern void camera_destroy(void *);
extern void heap_free(void *);

struct FrontendState {
    u8 pad0[0xd8];
    void *cam_a;     /* 0x0d8 */
    void *cam_b;     /* 0x0dc */
    u8 pad1[0x998 - 0xe0];
    void *save_buf;  /* 0x998 */
};

extern struct FrontendState *D_001F28FC;
extern u8 D_001F21E4;

/**
 * Shuts down the frontend subsystem: clears UI sprites and background image,
 * stops pad vibration and speech, destroys both frontend cameras, frees the
 * save buffer and frontend state (D_001F28FC), and resets D_001F21E4 to 4.
 *
 * @orig func_00183190
 */
void frontend_sys_shutdown(void)
{
    ui_sprite_slots_clear(1);
    ui_select_bimg(-1);
    pad_stop_all_vibration();
    stream_speech_abort();
    camera_destroy(D_001F28FC->cam_a);
    camera_destroy(D_001F28FC->cam_b);
    heap_free(D_001F28FC->save_buf);
    heap_free(D_001F28FC);
    D_001F28FC = NULL;
    D_001F21E4 = 4;
}
