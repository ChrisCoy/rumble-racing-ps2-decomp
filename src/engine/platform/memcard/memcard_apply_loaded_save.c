/* @orig func_0018C360 0x0018C360 */
#include "ps2types.h"

/*
 * func_0018C360:
 * Validates a checksum on a data buffer at 0x0022B200.
 * If checksum or magic doesn't match, stores error code -4 (0xFC) to 0x0022B1D9.
 * Otherwise, copies game/audio/track configuration data from 0x0022B200 into
 * the global state at 0x00228640, initializes various subsystems via external
 * functions (0x001AC3C0-0x001ACC00, 0x001262C0/0x00126660), and finalizes setup.
 */

extern void audio_set_ch2_volume(u8); /* func_001AC510 */
extern void audio_set_ch1_volume(u8); /* func_001AC4C0 */
extern void audio_set_ch4_volume(u8); /* func_001AC5C0 */
extern void audio_set_ch5_volume(u8); /* func_001AC620 */
extern void audio_set_output_mode(u8); /* func_001AC3C0 */
extern u8 audio_get_ch2_volume(void); /* func_001AC550 */
extern u8 audio_get_ch1_volume(void); /* func_001AC500 */
extern u8 audio_get_ch4_volume(void); /* func_001AC600 */
extern u8 audio_get_ch5_volume(void); /* func_001AC660 */
extern u8 audio_get_output_mode(void); /* func_001AC3E0 */
extern u32 stream_music_is_active(void); /* func_00126660 */
extern void stream_music_start(s32 param_1); /* func_001262C0 */
extern void audio_stop_music_stream(void); /* func_001AC6B0 */
extern void audio_flush(void); /* func_001ACC00 */

extern u16 D_0022D740;
extern u16 D_0022D742;
extern u16 D_0022B200;
extern u8 D_0022B1D9;
extern u8 D_0022B200_bytes[];
extern u8 D_00228640[];
extern u8 D_00228723;
extern u8 D_0022B218;
extern u16 D_0022B21A[];
extern u16 D_00228742[];
extern u32 *D_001F21C0;
extern u8 D_00228875;
extern u8 D_00228876;
extern u8 D_00228877;
extern u8 D_00228878;
extern u8 D_00228879;
extern u8 D_00228880;
extern u8 D_0022B34C;
extern u8 D_0022B34D;
extern u8 D_0022B354;
extern u8 D_0022B355;
extern u8 D_0022B356;
extern u8 D_0022B357;
extern u8 D_002288B0;
extern u8 D_002288B1;
extern u8 D_002288B2;
extern u8 D_002288B5;
extern u8 D_002288B6;
extern u8 D_002288B7;
extern u8 D_002288B8;
extern u8 D_0022B379;
extern u8 D_0022B37A;
extern u8 D_0022B37B;
extern u8 D_0022B37C;
extern u8 D_0022B37D;
extern u8 D_0022B37E;
extern u8 D_0022B37F;
extern u8 D_0022CB00;
extern u8 D_0022CB01;
extern u8 D_0022CB02;
extern u8 D_0022CB03;
extern u8 D_0022CB04;
extern u8 D_0022CB05;
extern u8 D_0022A03C;
extern u8 D_0022A03D;
extern u8 D_0022A03E;
extern u8 D_0022A03F;
extern u8 D_0022A040;
extern u8 D_0022A041;
extern u8 D_0022A048;
extern u8 D_0022A049;
extern u8 D_0022CB0C;
extern u8 D_0022CB0D;

void memcard_apply_loaded_save(void) {
    u16 saved_sum0;
    u16 saved_sum1;
    u32 sum0;
    u32 sum1;
    s32 i;
    s32 j;
    s32 k;

    u8 *src = (u8 *)0x0022B200;
    u8 *dst = (u8 *)0x00228640;

    saved_sum0 = *(u16 *)(src + 0x2540);
    saved_sum1 = *(u16 *)(src + 0x2542);
    sum1 = 0;
    sum0 = 0;
    *(u16 *)(src + 0x2542) = 0;
    *(u16 *)(src + 0x2540) = 0;

    for (i = 0; i < 0x2544; i++) {
        u8 val = src[i];
        sum1 = (sum1 + val) & 0xFFFF;
        sum0 = (sum0 + (i * val)) & 0xFFFF;
    }

    if (*(u16 *)src != 8 || (u16)saved_sum0 != (u16)sum0 || (u16)saved_sum1 != (u16)sum1) {
        *(s8 *)0x0022B1D9 = (s8)-4;
        return;
    }

    for (i = 0; i < 2; i++) {
        u8 *s = src + 2 + i * 11;
        u8 *d = dst + 0xC4 + i * 11;
        for (j = 0; j < 11; j++) {
            d[j] = s[j];
        }
    }

    *(u8 *)(dst + 0xEA) = *(u8 *)(src + 0x18); // dst 0x22872A / src 0x228723? 0x228723 = 0x22b218
    *(u8 *)0x00228723 = *(u8 *)(src + 0x18);

    {
        u16 *s16 = (u16 *)(src + 0x1A);
        u16 *d16 = (u16 *)(dst + 0x102); // 0x228640 + 0x102 = 0x228742
        for (i = 0; i < 0x99; i++) {
            d16[i] = s16[i];
        }
    }

    *(u32 *)(*(u32 *)0x001F21C0 + 0x20) = 0;

    *(u8 *)0x00228875 = *(u8 *)(src + 0x14C);
    *(u8 *)0x00228876 = *(u8 *)(src + 0x14D);
    *(u8 *)0x00228877 = *(u8 *)(src + 0x154);
    *(u8 *)0x00228878 = *(u8 *)(src + 0x155);
    *(u8 *)0x00228879 = *(u8 *)(src + 0x156);
    *(u8 *)0x00228880 = *(u8 *)(src + 0x157);

    for (i = 0; i < 3; i++) {
        dst[0x23A + i] = src[0x151 + i];
        dst[0x23D + i] = src[0x14E + i];
    }

    for (i = 0; i < 2; i++) {
        dst[0x241 + i] = src[0x158 + i];
        dst[0x243 + i] = src[0x15A + i];
    }

    for (i = 0; i < 3; i++) {
        dst[0x251 + i] = src[0x15C + i];
    }

    for (i = 0; i < 4; i++) {
        dst[0x255 + i] = src[0x15F + i];
    }

    for (i = 0; i < 2; i++) {
        dst[0x25A + i] = src[0x163 + i];
        dst[0x25C + i] = src[0x165 + i];
        dst[0x25E + i] = src[0x167 + i];
        dst[0x260 + i] = src[0x169 + i];
    }

    for (i = 0; i < 7; i++) {
        dst[0x262 + i] = src[0x16B + i];
        dst[0x269 + i] = src[0x172 + i];
    }

    *(u8 *)0x002288B0 = *(u8 *)(src + 0x179);
    *(u8 *)0x002288B1 = *(u8 *)(src + 0x17A);
    *(u8 *)0x002288B2 = *(u8 *)(src + 0x17B);
    *(u8 *)0x002288B5 = *(u8 *)(src + 0x17C);
    *(u8 *)0x002288B6 = *(u8 *)(src + 0x17D);
    *(u8 *)0x002288B7 = *(u8 *)(src + 0x17E);
    *(u8 *)0x002288B8 = *(u8 *)(src + 0x17F);

    for (i = 0; i < 8; i++) {
        for (j = 0; j < 2; j++) {
            f32 *fsrc = (f32 *)(src + 0x180 + i * 0x160 + j * 0xB0);
            f32 *fdst = (f32 *)(dst + 0x27C + i * 0x160 + j * 0xB0);
            for (k = 0; k < 11; k++) {
                fdst[k * 4 + 0] = fsrc[k * 4 + 0];
                fdst[k * 4 + 1] = fsrc[k * 4 + 1];
                fdst[k * 4 + 2] = fsrc[k * 4 + 2];
                fdst[k * 4 + 3] = fsrc[k * 4 + 3];
            }
        }
    }

    for (i = 0; i < 8; i++) {
        for (j = 0; j < 2; j++) {
            f32 *fsrc = (f32 *)(src + 0xC80 + i * 400 + j * 200);
            f32 *fdst = (f32 *)(dst + 0xD7C + i * 400 + j * 200);
            for (k = 0; k < 10; k++) {
                fdst[k * 5 + 0] = fsrc[k * 5 + 0];
                fdst[k * 5 + 1] = fsrc[k * 5 + 1];
                fdst[k * 5 + 2] = fsrc[k * 5 + 2];
                fdst[k * 5 + 3] = fsrc[k * 5 + 3];
                fdst[k * 5 + 4] = fsrc[k * 5 + 4];
            }
        }
    }

    audio_set_ch2_volume(*(u8 *)(src + 0x1902));
    audio_set_ch1_volume(*(u8 *)(src + 0x1900));
    audio_set_ch4_volume(*(u8 *)(src + 0x1903));
    audio_set_ch5_volume(*(u8 *)(src + 0x1901));
    audio_set_output_mode(*(u8 *)(src + 0x1905));

    *(u8 *)0x0022A03E = audio_get_ch2_volume();
    *(u8 *)0x0022A03C = audio_get_ch1_volume();
    *(u8 *)0x0022A03F = audio_get_ch4_volume();
    *(u8 *)0x0022A03D = audio_get_ch5_volume();
    *(u8 *)0x0022A041 = audio_get_output_mode();
    *(u8 *)0x0022A040 = *(u8 *)(src + 0x1904);

    if (audio_get_ch2_volume() == 0) {
        if (stream_music_is_active() != 0) {
            audio_stop_music_stream();
        }
    } else {
        if ((u8)stream_music_is_active() == 0) {
            stream_music_start(0);
        }
    }

    for (i = 0; i < 2; i++) {
        dst[0x1A02 + i] = src[0x1906 + i];
        dst[0x1A04 + i] = src[0x1908 + i];
        dst[0x1A06 + i] = src[0x190A + i];
    }

    *(u8 *)0x0022A048 = *(u8 *)(src + 0x190C);
    *(u8 *)0x0022A049 = *(u8 *)(src + 0x190D);

    for (i = 0; i < 13; i++) {
        u8 *s_base = src + i * 100;
        u8 *d_base = dst + i * 100;
        u8 *s2_base = src + i * 0x8C;
        u8 *d2_base = dst + i * 0x8C;

        for (j = 0; j < 5; j++) {
            f32 *fsrc = (f32 *)(s_base + 0x1910 + j * 0x14);
            f32 *fdst = (f32 *)(d_base + 0x1A0C + j * 0x14);
            fdst[0] = fsrc[0];
            fdst[1] = fsrc[1];
            fdst[2] = fsrc[2];
            fdst[3] = fsrc[3];
            fdst[4] = fsrc[4];

            f32 *fsrc2 = (f32 *)(s2_base + 0x1E24 + j * 0x1C);
            f32 *fdst2 = (f32 *)(d2_base + 0x1F20 + j * 0x1C);
            fdst2[0] = fsrc2[0];
            fdst2[1] = fsrc2[1];
            fdst2[2] = fsrc2[2];
            fdst2[3] = fsrc2[3];
            fdst2[4] = fsrc2[4];
            fdst2[5] = fsrc2[5];
            fdst2[6] = fsrc2[6];
        }
    }

    audio_flush();
}
