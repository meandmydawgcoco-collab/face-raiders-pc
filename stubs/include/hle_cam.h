/*
 * hle_cam.h — Windows/PC replacement for the 3DS camera service (cam:u).
 *
 * WHAT THIS IS
 *   On a real 3DS, a game asks the "cam:u" system service for pictures from
 *   the inner (selfie) camera or the two outer cameras. On a PC there is no
 *   cam:u, so we answer those requests ourselves with pictures from a webcam,
 *   a still image file, or a built-in test pattern.
 *
 * IMPORTANT LIMITATION
 *   SDL2 has NO camera API. (SDL3 added one: SDL_OpenCamera.) So this SDL2
 *   version ships two backends that need nothing extra:
 *     - CAM_SOURCE_TEST_PATTERN : moving colour bars, to prove the plumbing works
 *     - CAM_SOURCE_STILL_IMAGE  : a .bmp file (e.g. a photo of a face)
 *   A real webcam needs one more backend; see docs/SERVICE_STUBS.md
 *   ("Getting real webcam frames") for the two options (Windows Media
 *   Foundation, or SDL3's camera API).
 *
 * The command numbers in comments are the 3DS IPC command IDs, so you can
 * match each function to the 3DS documentation on 3dbrew.org.
 */
#ifndef HLE_CAM_H
#define HLE_CAM_H

#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Which physical 3DS camera the game asked for. */
typedef enum {
    CAM_SELECT_NONE      = 0,
    CAM_SELECT_OUT1      = 1, /* outer right */
    CAM_SELECT_IN1       = 2, /* inner (selfie) */
    CAM_SELECT_OUT2      = 4, /* outer left  */
} CamSelect;

/* Picture sizes a 3DS game can request (SetSize, 0x001F). */
typedef enum {
    CAM_SIZE_VGA = 0,      /* 640x480 */
    CAM_SIZE_QVGA,         /* 320x240 */
    CAM_SIZE_QQVGA,        /* 160x120 */
    CAM_SIZE_CIF,          /* 352x288 */
    CAM_SIZE_QCIF,         /* 176x144 */
    CAM_SIZE_DS_LCD,       /* 256x192 */
    CAM_SIZE_DS_LCDx4,     /* 512x384 */
    CAM_SIZE_CTR_TOP_LCD,  /* 400x240 */
} CamSize;

/* Pixel formats (SetOutputFormat, 0x0025). */
typedef enum {
    CAM_OUTPUT_YUV422 = 0, /* YUYV, 2 bytes per pixel */
    CAM_OUTPUT_RGB565 = 1, /* 2 bytes per pixel */
} CamOutputFormat;

/* Where PC pictures come from. */
typedef enum {
    CAM_SOURCE_TEST_PATTERN = 0,
    CAM_SOURCE_STILL_IMAGE,
    CAM_SOURCE_WEBCAM,     /* TODO: not implemented in the SDL2 build */
} CamSource;

typedef struct {
    CamSource   source;
    const char *still_image_path; /* used by CAM_SOURCE_STILL_IMAGE (.bmp) */
    int         mirror_selfie;    /* 1 = flip the inner camera like a mirror */
} CamConfig;

/* Lifecycle: DriverInitialize (0x0039) / DriverFinalize (0x003A). */
int  hle_cam_init(const CamConfig *cfg);   /* returns 0 on success */
void hle_cam_shutdown(void);

/* Activate (0x0013): which camera is "on". */
void hle_cam_activate(CamSelect which);

/* SetSize (0x001F) and SetOutputFormat (0x0025). */
void hle_cam_set_size(CamSize size);
void hle_cam_set_output_format(CamOutputFormat fmt);

/* StartCapture (0x0001) / StopCapture (0x0002) / IsBusy (0x0003). */
void hle_cam_start_capture(void);
void hle_cam_stop_capture(void);
int  hle_cam_is_busy(void);

/*
 * Call once per emulated frame. If capture is running, writes one picture
 * into `dest` (the game's buffer, set up with SetReceiving 0x0007) in the
 * requested size and format. Returns the number of bytes written, or 0.
 * After this returns >0, the runtime should signal the game's
 * "receive finished" event.
 */
size_t hle_cam_tick(uint8_t *dest, size_t dest_capacity);

/* Helper: width/height for a CamSize. */
void hle_cam_size_dims(CamSize size, int *w, int *h);

#ifdef __cplusplus
}
#endif
#endif /* HLE_CAM_H */
