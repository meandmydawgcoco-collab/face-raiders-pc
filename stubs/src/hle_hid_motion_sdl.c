/*
 * hle_hid_motion_sdl.c — SDL2 implementation of hle_hid_motion.h.
 * Fakes the 3DS gyroscope + accelerometer from a controller gyro, the right
 * stick, or the mouse.
 */
#include "hle_hid_motion.h"

#include <SDL.h>
#include <math.h>
#include <string.h>

#define RAD2DEG 57.29577951f
#define STANDARD_G 9.80665f

static struct {
    MotionConfig cfg;
    MotionSource active;
    SDL_GameController *pad;
    int accel_on, gyro_on;
    float pitch_deg, yaw_deg;      /* where the "virtual 3DS" is pointing */
    float mouse_dx, mouse_dy;      /* mouse movement since last sample */
} g_m;

static int16_t to_i16(float v)
{
    if (v >  32767.0f) v =  32767.0f;
    if (v < -32768.0f) v = -32768.0f;
    return (int16_t)lrintf(v);
}

/* Look for a controller that has a real gyro. */
static void find_gyro_pad(void)
{
    for (int i = 0; i < SDL_NumJoysticks(); i++) {
        if (!SDL_IsGameController(i)) continue;
        SDL_GameController *p = SDL_GameControllerOpen(i);
        if (!p) continue;
        if (SDL_GameControllerHasSensor(p, SDL_SENSOR_GYRO)) {
            SDL_GameControllerSetSensorEnabled(p, SDL_SENSOR_GYRO, SDL_TRUE);
            if (SDL_GameControllerHasSensor(p, SDL_SENSOR_ACCEL))
                SDL_GameControllerSetSensorEnabled(p, SDL_SENSOR_ACCEL, SDL_TRUE);
            if (g_m.pad) SDL_GameControllerClose(g_m.pad);
            g_m.pad = p;
            return;
        }
        /* Keep a stick-only pad if nothing better shows up. */
        if (!g_m.pad) g_m.pad = p; else SDL_GameControllerClose(p);
    }
}

static void choose_source(void)
{
    int has_gyro = g_m.pad && SDL_GameControllerHasSensor(g_m.pad, SDL_SENSOR_GYRO);
    switch (g_m.cfg.source) {
    case MOTION_SOURCE_AUTO:
        g_m.active = has_gyro ? MOTION_SOURCE_CONTROLLER_GYRO
                   : g_m.pad  ? MOTION_SOURCE_RIGHT_STICK
                              : MOTION_SOURCE_MOUSE;
        break;
    case MOTION_SOURCE_CONTROLLER_GYRO:
        g_m.active = has_gyro ? MOTION_SOURCE_CONTROLLER_GYRO : MOTION_SOURCE_RIGHT_STICK;
        break;
    default:
        g_m.active = g_m.cfg.source;
    }
}

int hle_motion_init(const MotionConfig *cfg)
{
    memset(&g_m, 0, sizeof g_m);
    g_m.cfg = *cfg;
    if (g_m.cfg.stick_max_dps    <= 0) g_m.cfg.stick_max_dps    = 180.0f;
    if (g_m.cfg.mouse_dps_per_px <= 0) g_m.cfg.mouse_dps_per_px = 0.25f;
    if (SDL_InitSubSystem(SDL_INIT_GAMECONTROLLER | SDL_INIT_SENSOR) != 0) {
        SDL_Log("motion: SDL init failed: %s", SDL_GetError());
        return -1;
    }
    find_gyro_pad();
    choose_source();
    SDL_Log("motion: using %s", hle_motion_source_name());
    return 0;
}

void hle_motion_shutdown(void)
{
    if (g_m.pad) SDL_GameControllerClose(g_m.pad);
    memset(&g_m, 0, sizeof g_m);
}

void hle_motion_enable_accel(int on) { g_m.accel_on = on; }
void hle_motion_enable_gyro(int on)  { g_m.gyro_on  = on; }
void hle_motion_recenter(void)       { g_m.pitch_deg = g_m.yaw_deg = 0; }

void hle_motion_handle_event(const SDL_Event *ev)
{
    switch (ev->type) {
    case SDL_MOUSEMOTION:
        g_m.mouse_dx += (float)ev->motion.xrel;
        g_m.mouse_dy += (float)ev->motion.yrel;
        break;
    case SDL_CONTROLLERDEVICEADDED:
    case SDL_CONTROLLERDEVICEREMOVED:
        find_gyro_pad();
        choose_source();
        break;
    default:
        break;
    }
}

const char *hle_motion_source_name(void)
{
    switch (g_m.active) {
    case MOTION_SOURCE_CONTROLLER_GYRO: return "controller gyro";
    case MOTION_SOURCE_RIGHT_STICK:     return "right stick";
    case MOTION_SOURCE_MOUSE:           return "mouse";
    default:                            return "none";
    }
}

int hle_motion_sample(float dt, MotionSample *out)
{
    float pitch_dps = 0, yaw_dps = 0, roll_dps = 0;
    float ax = 0, ay = 0, az = -1.0f; /* in g; "lying flat, screen up" TO VERIFY */

    memset(out, 0, sizeof *out);
    if (!g_m.accel_on && !g_m.gyro_on)
        return 0;
    if (dt <= 0) dt = 1.0f / 60.0f;

    if (g_m.active == MOTION_SOURCE_CONTROLLER_GYRO && g_m.pad) {
        float gyro[3] = {0}, acc[3] = {0};
        /* SDL gives radians/second and metres/second². */
        SDL_GameControllerGetSensorData(g_m.pad, SDL_SENSOR_GYRO, gyro, 3);
        pitch_dps = gyro[0] * RAD2DEG;
        yaw_dps   = gyro[1] * RAD2DEG;
        roll_dps  = gyro[2] * RAD2DEG;
        if (SDL_GameControllerGetSensorData(g_m.pad, SDL_SENSOR_ACCEL, acc, 3) == 0) {
            ax = acc[0] / STANDARD_G; ay = acc[1] / STANDARD_G; az = acc[2] / STANDARD_G;
        }
    } else if (g_m.active == MOTION_SOURCE_RIGHT_STICK && g_m.pad) {
        float rx = SDL_GameControllerGetAxis(g_m.pad, SDL_CONTROLLER_AXIS_RIGHTX) / 32767.0f;
        float ry = SDL_GameControllerGetAxis(g_m.pad, SDL_CONTROLLER_AXIS_RIGHTY) / 32767.0f;
        if (fabsf(rx) < 0.15f) rx = 0; /* dead zone */
        if (fabsf(ry) < 0.15f) ry = 0;
        yaw_dps   = -rx * g_m.cfg.stick_max_dps;
        pitch_dps = -ry * g_m.cfg.stick_max_dps;
    } else { /* mouse */
        yaw_dps   = -g_m.mouse_dx * g_m.cfg.mouse_dps_per_px / dt;
        pitch_dps = -g_m.mouse_dy * g_m.cfg.mouse_dps_per_px / dt;
        g_m.mouse_dx = g_m.mouse_dy = 0;
    }
    if (g_m.cfg.invert_pitch) pitch_dps = -pitch_dps;

    /* For stick/mouse there is no real accelerometer, so make gravity tilt
     * along with the virtual pitch (like Citra/zakuro's motion emulation). */
    g_m.pitch_deg += pitch_dps * dt;
    g_m.yaw_deg   += yaw_dps * dt;
    if (g_m.active != MOTION_SOURCE_CONTROLLER_GYRO) {
        float p = g_m.pitch_deg / RAD2DEG;
        ax = 0; ay = sinf(p); az = -cosf(p);
    }

    /* TODO(verify): 3DS axis order and signs. Test in-game: turn right and
     * check the view turns right; swap/negate here until it does. */
    out->gyro_x  = to_i16(pitch_dps * HLE_GYRO_RAW_PER_DPS);
    out->gyro_y  = to_i16(yaw_dps   * HLE_GYRO_RAW_PER_DPS);
    out->gyro_z  = to_i16(roll_dps  * HLE_GYRO_RAW_PER_DPS);
    out->accel_x = to_i16(ax * HLE_ACCEL_RAW_PER_G);
    out->accel_y = to_i16(ay * HLE_ACCEL_RAW_PER_G);
    out->accel_z = to_i16(az * HLE_ACCEL_RAW_PER_G);
    return 1;
}
