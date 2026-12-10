/*
 * hle_mic.h — Windows/PC replacement for the 3DS microphone service (mic:u).
 *
 * WHAT THIS IS
 *   A 3DS game gives mic:u a block of shared memory and says "start sampling
 *   at this rate in this format". The service then keeps writing sound into
 *   that block as a ring buffer, and stores the current write position in
 *   the block's last 4 bytes. We do the same with the PC's microphone, using
 *   SDL2's audio capture (SDL_OpenAudioDevice with iscapture = 1).
 *
 *   We are not sure Face Raiders uses the microphone at all. Check this in
 *   the Phase 3 logs (see GUIDE.md). If it never calls mic:u, you can skip
 *   this file.
 */
#ifndef HLE_MIC_H
#define HLE_MIC_H

#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Encodings a game can request in StartSampling (0x0003). */
typedef enum {
    MIC_ENC_PCM8          = 0, /* unsigned 8-bit  */
    MIC_ENC_PCM16         = 1, /* unsigned 16-bit */
    MIC_ENC_PCM8_SIGNED   = 2,
    MIC_ENC_PCM16_SIGNED  = 3,
} MicEncoding;

/* Sample rates the 3DS mic supports (approximate Hz values). */
typedef enum {
    MIC_RATE_32730 = 0,
    MIC_RATE_16360 = 1,
    MIC_RATE_10910 = 2,
    MIC_RATE_8180  = 3,
} MicRate;

int  hle_mic_init(const char *device_name_or_null); /* NULL = default mic */
void hle_mic_shutdown(void);

/* MapSharedMem (0x0001) / UnmapSharedMem (0x0002). */
void hle_mic_map_shared(uint8_t *block, size_t size);
void hle_mic_unmap_shared(void);

/* StartSampling (0x0003). `offset`/`length` say which part of the block
 * holds samples; `loop` = 1 means wrap around forever. */
int  hle_mic_start(MicEncoding enc, MicRate rate,
                   uint32_t offset, uint32_t length, int loop);
/* StopSampling (0x0005) / IsSampling (0x0006). */
void hle_mic_stop(void);
int  hle_mic_is_sampling(void);

/* SetGain (0x0008), 0..119 on hardware. Applied as a simple volume. */
void hle_mic_set_gain(uint8_t gain);

/*
 * Call once per emulated frame. Moves new microphone audio into the shared
 * block. Returns 1 if the buffer wrapped (the runtime should then signal
 * the event from GetBufferFullEvent, 0x0007), else 0.
 */
int  hle_mic_tick(void);

#ifdef __cplusplus
}
#endif
#endif /* HLE_MIC_H */
