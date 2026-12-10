/*
 * hle_mic_sdl.c — SDL2 implementation of hle_mic.h (3DS mic:u replacement).
 * Captures from the PC microphone and writes into the game's shared block
 * in the format the game asked for.
 */
#include "hle_mic.h"

#include <SDL.h>
#include <string.h>

static const int k_rates[] = { 32730, 16360, 10910, 8180 };

static struct {
    SDL_AudioDeviceID dev;
    SDL_AudioStream  *conv;     /* converts PC rate -> 3DS rate */
    uint8_t *block; size_t block_size;
    MicEncoding enc;
    uint32_t offset, length, pos;
    int loop, sampling;
    float gain;
} g_mic;

int hle_mic_init(const char *device_name)
{
    SDL_AudioSpec want, have;
    memset(&g_mic, 0, sizeof g_mic);
    g_mic.gain = 1.0f;
    if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0) return -1;

    SDL_zero(want);
    want.freq = 48000; want.format = AUDIO_S16SYS; want.channels = 1; want.samples = 1024;
    want.callback = NULL; /* we pull with SDL_DequeueAudio instead */
    g_mic.dev = SDL_OpenAudioDevice(device_name, 1 /* capture */, &want, &have,
                                    SDL_AUDIO_ALLOW_FREQUENCY_CHANGE);
    if (!g_mic.dev) {
        SDL_Log("mic: no microphone (%s); the game will hear silence", SDL_GetError());
        return -1;
    }
    /* have.freq may differ from 48000; the stream is rebuilt in hle_mic_start. */
    return 0;
}

void hle_mic_shutdown(void)
{
    if (g_mic.conv) SDL_FreeAudioStream(g_mic.conv);
    if (g_mic.dev)  SDL_CloseAudioDevice(g_mic.dev);
    memset(&g_mic, 0, sizeof g_mic);
}

void hle_mic_map_shared(uint8_t *block, size_t size) { g_mic.block = block; g_mic.block_size = size; }
void hle_mic_unmap_shared(void) { hle_mic_stop(); g_mic.block = NULL; g_mic.block_size = 0; }
void hle_mic_set_gain(uint8_t gain) { g_mic.gain = 0.25f + (gain / 119.0f) * 3.75f; }
int  hle_mic_is_sampling(void) { return g_mic.sampling; }

int hle_mic_start(MicEncoding enc, MicRate rate, uint32_t offset, uint32_t length, int loop)
{
    if (!g_mic.block || offset + length + 4 > g_mic.block_size || (int)rate < 0 || rate > MIC_RATE_8180)
        return -1;
    g_mic.enc = enc; g_mic.offset = offset; g_mic.length = length;
    g_mic.loop = loop; g_mic.pos = 0;
    if (g_mic.conv) SDL_FreeAudioStream(g_mic.conv);
    g_mic.conv = SDL_NewAudioStream(AUDIO_S16SYS, 1, 48000, AUDIO_S16SYS, 1, k_rates[rate]);
    if (g_mic.dev) { SDL_ClearQueuedAudio(g_mic.dev); SDL_PauseAudioDevice(g_mic.dev, 0); }
    g_mic.sampling = 1;
    return 0;
}

void hle_mic_stop(void)
{
    if (g_mic.dev) SDL_PauseAudioDevice(g_mic.dev, 1);
    g_mic.sampling = 0;
}

static void write_position(void)
{
    /* The 3DS keeps the current write offset in the block's last 4 bytes. */
    uint32_t p = g_mic.pos;
    memcpy(g_mic.block + g_mic.block_size - 4, &p, 4);
}

int hle_mic_tick(void)
{
    int16_t in[2048], out[2048];
    int wrapped = 0;
    int bytes_per_sample;

    if (!g_mic.sampling || !g_mic.block || !g_mic.conv) return 0;
    bytes_per_sample = (g_mic.enc == MIC_ENC_PCM16 || g_mic.enc == MIC_ENC_PCM16_SIGNED) ? 2 : 1;

    if (g_mic.dev) {
        Uint32 got;
        while ((got = SDL_DequeueAudio(g_mic.dev, in, sizeof in)) > 0)
            SDL_AudioStreamPut(g_mic.conv, in, (int)got);
    } else {
        /* No microphone: feed ~1/60 s of silence so the game keeps going. */
        memset(in, 0, 1600);
        SDL_AudioStreamPut(g_mic.conv, in, 1600);
    }

    for (;;) {
        int got = SDL_AudioStreamGet(g_mic.conv, out, sizeof out);
        if (got <= 0) break;
        for (int i = 0; i < got / 2; i++) {
            float s = out[i] * g_mic.gain;
            int16_t v = (int16_t)(s > 32767 ? 32767 : s < -32768 ? -32768 : s);
            uint8_t *dst = g_mic.block + g_mic.offset + g_mic.pos;
            switch (g_mic.enc) {
            case MIC_ENC_PCM8:         dst[0] = (uint8_t)((v >> 8) + 128); break;
            case MIC_ENC_PCM8_SIGNED:  dst[0] = (uint8_t)(int8_t)(v >> 8); break;
            case MIC_ENC_PCM16: { uint16_t u = (uint16_t)(v + 32768); memcpy(dst, &u, 2); break; }
            case MIC_ENC_PCM16_SIGNED: memcpy(dst, &v, 2); break;
            }
            g_mic.pos += (uint32_t)bytes_per_sample;
            if (g_mic.pos + (uint32_t)bytes_per_sample > g_mic.length) {
                wrapped = 1;
                g_mic.pos = 0;
                if (!g_mic.loop) { hle_mic_stop(); write_position(); return 1; }
            }
        }
    }
    write_position();
    return wrapped;
}
