/*
 * hle_hid_motion.h — Windows/PC replacement for the 3DS motion sensors,
 * which games reach through the HID service (hid:USER).
 *
 * WHAT THIS IS
 *   Face Raiders is aimed by physically turning the 3DS around you. The game
 *   reads that movement from the gyroscope and accelerometer. On a PC we
 *   fake those readings from, in order of preference:
 *     1. a controller's real gyro, through SDL2's sensor API
 *        (works with e.g. DualShock 4 / DualSense / Switch Pro controllers)
 *     2. the right analog stick ("stick aiming")
 *     3. the mouse ("mouse look")
 *
 * UNITS (what the 3DS game expects)
 *   Accelerometer: about 512 raw units per 1 g of gravity.
 *   Gyroscope:     14.375 raw units per degree-per-second
 *                  (the value the 3DS returns from
 *                  GetGyroscopeLowRawToDpsCoefficient, 0x0015).
 */
#ifndef HLE_HID_MOTION_H
#define HLE_HID_MOTION_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HLE_ACCEL_RAW_PER_G      512.0f
#define HLE_GYRO_RAW_PER_DPS     14.375f

/* One reading, already in 3DS raw units. */
typedef struct {
    int16_t accel_x, accel_y, accel_z;
    int16_t gyro_x,  gyro_y,  gyro_z;   /* gyro_x = pitch, gyro_y = yaw, gyro_z = roll (TO VERIFY) */
} MotionSample;

typedef enum {
    MOTION_SOURCE_AUTO = 0,  /* real gyro if found, else right stick */
    MOTION_SOURCE_CONTROLLER_GYRO,
    MOTION_SOURCE_RIGHT_STICK,
    MOTION_SOURCE_MOUSE,
} MotionSource;

typedef struct {
    MotionSource source;
    float stick_max_dps;     /* how fast a full stick push turns you, e.g. 180 */
    float mouse_dps_per_px;  /* mouse sensitivity, e.g. 0.25 */
    int   invert_pitch;      /* 1 = up is down */
} MotionConfig;

int  hle_motion_init(const MotionConfig *cfg);  /* call after SDL_Init */
void hle_motion_shutdown(void);

/* EnableAccelerometer (0x0011) / DisableAccelerometer (0x0012). */
void hle_motion_enable_accel(int on);
/* EnableGyroscopeLow (0x0013) / DisableGyroscopeLow (0x0014). */
void hle_motion_enable_gyro(int on);

/* Feed SDL events in (needed for mouse mode and controller hot-plug). */
union SDL_Event; /* forward declaration; SDL_Event is a union in SDL2 */
void hle_motion_handle_event(const union SDL_Event *ev);

/*
 * Call once per emulated frame. Fills `out` with the newest reading.
 * The runtime then writes it into the accelerometer / gyroscope rings in
 * HID shared memory and signals the "HID:Accelerometer" / "HID:Gyroscope"
 * events. Returns 1 if motion is enabled, 0 otherwise.
 */
int hle_motion_sample(float dt_seconds, MotionSample *out);

/* Re-centre: treat the current direction as "straight ahead". */
void hle_motion_recenter(void);

/* Name of the active source, for an on-screen hint. */
const char *hle_motion_source_name(void);

#ifdef __cplusplus
}
#endif
#endif /* HLE_HID_MOTION_H */
