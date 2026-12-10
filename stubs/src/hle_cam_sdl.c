/*
 * hle_cam_sdl.c — SDL2 implementation of hle_cam.h (3DS cam:u replacement).
 * See hle_cam.h for the overview. Plain-English comments throughout.
 */
#include "hle_cam.h"

#include <SDL.h>
#include <string.h>

static struct {
    int             initialised;
    CamConfig       cfg;
    CamSelect       active;
    CamSize         size;
    CamOutputFormat format;
    int             capturing;
    uint32_t        frame_counter;
    SDL_Surface    *still;          /* still image, converted to RGB888 */
} g_cam;

void hle_cam_size_dims(CamSize size, int *w, int *h)
{
    static const int dims[][2] = {
        {640, 480}, {320, 240}, {160, 120}, {352, 288},
        {176, 144}, {256, 192}, {512, 384}, {400, 240},
    };
    if ((int)size < 0 || (int)size >= (int)(sizeof dims / sizeof dims[0]))
        size = CAM_SIZE_VGA;
    *w = dims[size][0];
    *h = dims[size][1];
}

int hle_cam_init(const CamConfig *cfg)
{
    memset(&g_cam, 0, sizeof g_cam);
    g_cam.cfg    = *cfg;
    g_cam.size   = CAM_SIZE_VGA;
    g_cam.format = CAM_OUTPUT_YUV422;

    if (cfg->source == CAM_SOURCE_STILL_IMAGE) {
        SDL_Surface *raw = SDL_LoadBMP(cfg->still_image_path);
        if (!raw) {
            SDL_Log("cam: could not load '%s' (%s); using test pattern",
                    cfg->still_image_path ? cfg->still_image_path : "(null)",
                    SDL_GetError());
            g_cam.cfg.source = CAM_SOURCE_TEST_PATTERN;
        } else {
            g_cam.still = SDL_ConvertSurfaceFormat(raw, SDL_PIXELFORMAT_RGB888, 0);
            SDL_FreeSurface(raw);
        }
    } else if (cfg->source == CAM_SOURCE_WEBCAM) {
        /* TODO(webcam): SDL2 cannot open webcams. See docs/SERVICE_STUBS.md. */
        SDL_Log("cam: webcam backend not built yet; using test pattern");
        g_cam.cfg.source = CAM_SOURCE_TEST_PATTERN;
    }
    g_cam.initialised = 1;
    return 0;
}

void hle_cam_shutdown(void)
{
    if (g_cam.still) SDL_FreeSurface(g_cam.still);
    memset(&g_cam, 0, sizeof g_cam);
}

void hle_cam_activate(CamSelect which)             { g_cam.active = which; }
void hle_cam_set_size(CamSize size)                { g_cam.size = size; }
void hle_cam_set_output_format(CamOutputFormat f)  { g_cam.format = f; }
void hle_cam_start_capture(void)                   { g_cam.capturing = 1; }
void hle_cam_stop_capture(void)                    { g_cam.capturing = 0; }
int  hle_cam_is_busy(void)                         { return g_cam.capturing; }

/* Get one source pixel (r,g,b) for output position (x,y) of a w*h picture. */
static void source_pixel(int x, int y, int w, int h, uint8_t *r, uint8_t *g, uint8_t *b)
{
    if (g_cam.cfg.mirror_selfie && g_cam.active == CAM_SELECT_IN1)
        x = w - 1 - x;

    if (g_cam.cfg.source == CAM_SOURCE_STILL_IMAGE && g_cam.still) {
        /* Nearest-neighbour scale of the still image to the requested size. */
        int sx = x * g_cam.still->w / w;
        int sy = y * g_cam.still->h / h;
        const uint8_t *row = (const uint8_t *)g_cam.still->pixels + sy * g_cam.still->pitch;
        uint32_t px = ((const uint32_t *)row)[sx];
        *r = (uint8_t)(px >> 16); *g = (uint8_t)(px >> 8); *b = (uint8_t)px;
        return;
    }
    /* Test pattern: eight colour bars that slowly scroll, so you can see
     * that new frames are arriving. */
    static const uint8_t bars[8][3] = {
        {255,255,255},{255,255,0},{0,255,255},{0,255,0},
        {255,0,255},{255,0,0},{0,0,255},{0,0,0},
    };
    int bar = ((x + (int)g_cam.frame_counter) * 8 / w) & 7;
    (void)h;
    *r = bars[bar][0]; *g = bars[bar][1]; *b = bars[bar][2];
}

static uint8_t clamp_u8(int v) { return (uint8_t)(v < 0 ? 0 : v > 255 ? 255 : v); }

size_t hle_cam_tick(uint8_t *dest, size_t cap)
{
    int w, h;
    size_t need;

    if (!g_cam.initialised || !g_cam.capturing || g_cam.active == CAM_SELECT_NONE || !dest)
        return 0;

    hle_cam_size_dims(g_cam.size, &w, &h);
    need = (size_t)w * (size_t)h * 2; /* both formats are 2 bytes per pixel */
    if (cap < need)
        return 0;

    for (int y = 0; y < h; y++) {
        uint8_t *out = dest + (size_t)y * (size_t)w * 2;
        if (g_cam.format == CAM_OUTPUT_RGB565) {
            for (int x = 0; x < w; x++) {
                uint8_t r, g, b;
                source_pixel(x, y, w, h, &r, &g, &b);
                uint16_t v = (uint16_t)(((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3));
                out[x * 2]     = (uint8_t)(v & 0xFF);  /* little-endian */
                out[x * 2 + 1] = (uint8_t)(v >> 8);
            }
        } else { /* YUV422 as Y0 U Y1 V (BT.601) */
            for (int x = 0; x < w; x += 2) {
                uint8_t r0, g0, b0, r1, g1, b1;
                source_pixel(x,     y, w, h, &r0, &g0, &b0);
                source_pixel(x + 1, y, w, h, &r1, &g1, &b1);
                int y0 = ( 66 * r0 + 129 * g0 +  25 * b0 + 128) / 256 + 16;
                int y1 = ( 66 * r1 + 129 * g1 +  25 * b1 + 128) / 256 + 16;
                int ra = (r0 + r1) / 2, ga = (g0 + g1) / 2, ba = (b0 + b1) / 2;
                int u  = (-38 * ra -  74 * ga + 112 * ba + 128) / 256 + 128;
                int v  = (112 * ra -  94 * ga -  18 * ba + 128) / 256 + 128;
                out[x * 2]     = clamp_u8(y0);
                out[x * 2 + 1] = clamp_u8(u);
                out[x * 2 + 2] = clamp_u8(y1);
                out[x * 2 + 3] = clamp_u8(v);
            }
        }
    }
    /* TODO(verify): the exact byte order the 3DS uses for YUV422 should be
     * checked against 3dbrew.org / zakuro's cam.rs before relying on it. */
    g_cam.frame_counter++;
    return need;
}
