/*
 * stub_smoke.c — a tiny self-test for the PC service stubs.
 * It does not run the game. It only checks that each stub starts up and
 * produces data of the right size, so you know your toolchain works.
 */
#include <SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include "hle_cam.h"
#include "hle_hid_motion.h"
#include "hle_mic.h"

int main(int argc, char **argv)
{
    (void)argc; (void)argv;
    int failures = 0;
    if (SDL_Init(SDL_INIT_EVENTS) != 0) { printf("SDL_Init failed: %s\n", SDL_GetError()); return 1; }

    /* Camera: ask for a 640x480 YUV picture from the test pattern. */
    CamConfig cc = { CAM_SOURCE_TEST_PATTERN, NULL, 1 };
    hle_cam_init(&cc);
    hle_cam_activate(CAM_SELECT_IN1);
    hle_cam_set_size(CAM_SIZE_VGA);
    hle_cam_start_capture();
    uint8_t *frame = malloc(640 * 480 * 2);
    size_t n = hle_cam_tick(frame, 640 * 480 * 2);
    printf("camera : %zu bytes (expected %d) %s\n", n, 640 * 480 * 2, n == 640u * 480u * 2u ? "OK" : "FAIL");
    failures += n != 640u * 480u * 2u;
    hle_cam_shutdown(); free(frame);

    /* Motion: with no controller this falls back to the mouse. */
    MotionConfig mc = { MOTION_SOURCE_AUTO, 0, 0, 0 };
    hle_motion_init(&mc);
    hle_motion_enable_accel(1); hle_motion_enable_gyro(1);
    MotionSample s;
    int on = hle_motion_sample(1.0f / 60.0f, &s);
    printf("motion : source=%s accel=(%d,%d,%d) %s\n", hle_motion_source_name(),
           s.accel_x, s.accel_y, s.accel_z, (on && s.accel_z == -512) ? "OK" : "FAIL");
    failures += !(on && s.accel_z == -512);
    hle_motion_shutdown();

    /* Microphone: map a fake 4 KiB shared block and sample into it. */
    static uint8_t block[4096 + 4];
    hle_mic_init(NULL); /* may report "no microphone"; that's fine here */
    hle_mic_map_shared(block, sizeof block);
    int ok = hle_mic_start(MIC_ENC_PCM16_SIGNED, MIC_RATE_16360, 0, 4096, 1) == 0;
    hle_mic_tick();
    printf("mic    : start %s, sampling=%d\n", ok ? "OK" : "FAIL", hle_mic_is_sampling());
    failures += !ok;
    hle_mic_shutdown();

    SDL_Quit();
    printf(failures ? "SOME CHECKS FAILED\n" : "ALL CHECKS PASSED\n");
    return failures ? 1 : 0;
}
