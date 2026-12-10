# Windows 11 replacement stubs: camera, gyroscope, microphone

A 3DS game can't touch hardware directly. It sends requests to **system services**,
named mailboxes like `cam:u`. A recompiled game still sends those requests, so on
Windows something has to answer them. That "something" is a **service stub**
(also called HLE, high-level emulation).

The code lives in `stubs/`:

```
stubs/
  include/hle_cam.h          camera API (cam:u)
  include/hle_hid_motion.h   gyroscope + accelerometer API (hid:USER)
  include/hle_mic.h          microphone API (mic:u)
  src/*_sdl.c                SDL2 implementations
  test/stub_smoke.c          self-test: proves each stub starts and returns data
  CMakeLists.txt
```

> **How this relates to Zakuro:** Zakuro (our runtime) already answers all three
> services in Rust (see `docs/RESEARCH.md`). Use Zakuro's versions first. These
> C/SDL2 stubs are the plan for a standalone build, and a reference for fixing
> Zakuro's versions if Face Raiders needs something they don't do yet.

Command IDs below are the 3DS's own numbers. Look them up on 3dbrew.org
(search "Camera Services", "HID Services", "MIC Services").

---

## 1. Camera: `cam:u` → `hle_cam_sdl.c`

**What Face Raiders does with it:** takes your photo with the inner camera to make
enemy faces, then shows the live outer-camera feed behind the enemies (augmented reality).

| 3DS command | ID | Our function | PC behaviour |
|---|---|---|---|
| DriverInitialize / DriverFinalize | 0x0039 / 0x003A | `hle_cam_init` / `hle_cam_shutdown` | Open/close the picture source |
| Activate | 0x0013 | `hle_cam_activate` | Remember inner vs outer. One PC camera serves both |
| SetSize | 0x001F | `hle_cam_set_size` | VGA, QVGA, 400×240, etc. We scale to fit |
| SetOutputFormat | 0x0025 | `hle_cam_set_output_format` | YUV422 or RGB565 |
| StartCapture / StopCapture / IsBusy | 0x0001 / 0x0002 / 0x0003 | same names | Start or stop handing out frames |
| SetReceiving + "receive finished" event | 0x0007 | `hle_cam_tick` | Each frame, copy a picture into the game's buffer |
| FlipImage | 0x001D | *TODO* | Mirror or flip |
| GetStereoCameraCalibrationData | 0x002B | *TODO, return fixed values* | No stereo camera on PC |
| Exposure, white balance, sharpness, etc. | various | *accept and ignore* | Return "success" and do nothing |

**Getting real webcam frames.** SDL2 has **no camera API**, so the SDL2 stub ships
with a test pattern and a still-image (`.bmp`) source. For a live webcam, pick one:

1. **Move the stubs to SDL3** (recommended). SDL3 has `SDL_OpenCamera` /
   `SDL_AcquireCameraFrame`, and it's what nathsou/3dsrecomp uses. The other two stubs
   port over almost line for line.
2. **Windows Media Foundation** (`IMFSourceReader`), Windows' own camera API. It's what
   Zakuro uses through the `nokhwa` crate. More code, no extra dependency.

**ROG Xbox Ally X note:** as far as we know it has no built-in camera. Check yours.
If it has none, use a USB webcam, or the still-image source for the selfie step.

**Widescreen tie-in:** the 3DS camera is 4:3 (640×480). Most webcams are 16:9. For
a 16:9 game, crop the webcam to 4:3 before handing frames to the game, and draw the
full 16:9 feed behind the game separately.

---

## 2. Gyroscope + accelerometer: `hid:USER` → `hle_hid_motion_sdl.c`

**What Face Raiders does with it:** aiming. You physically turn around to look for enemies.

| 3DS command | ID | Our function | PC behaviour |
|---|---|---|---|
| EnableAccelerometer / Disable | 0x0011 / 0x0012 | `hle_motion_enable_accel` | Turn readings on or off |
| EnableGyroscopeLow / Disable | 0x0013 / 0x0014 | `hle_motion_enable_gyro` | Turn readings on or off |
| GetGyroscopeLowRawToDpsCoefficient | 0x0015 | constant `HLE_GYRO_RAW_PER_DPS` = 14.375 | Return 14.375 |
| GetGyroscopeLowCalibrateParam | 0x0016 | *return zeros* | Matches what Zakuro does |
| HID shared memory rings + events | via GetIPCHandles 0x000A | `hle_motion_sample` | Each frame, the runtime writes our sample into shared memory and signals `HID:Gyroscope` / `HID:Accelerometer` |

**Where motion comes from on PC** (chosen automatically, best first):

1. **A controller with a real gyro**, read with SDL2's sensor API
   (`SDL_GameControllerSetSensorEnabled(pad, SDL_SENSOR_GYRO, SDL_TRUE)`).
   Works with DualShock 4, DualSense and Switch Pro controllers. SDL gives
   radians/second, and we convert to the 3DS's 14.375 raw units per degree/second.
2. **Right stick:** a full push turns you at `stick_max_dps` (default 180°/s).
3. **Mouse:** for desktop testing.

**ROG Xbox Ally X note:** the built-in controller shows up to Windows as an Xbox-style
controller, and that interface has no gyro data. We're not sure whether the Ally X's
internal motion sensor can be read through SDL. Plan on **right-stick aiming** on the
handheld itself, plus gyro when a DualSense or Switch Pro controller is connected.
(Steam Input's "gyro to mouse" could also feed the mouse mode.)

**Must verify in-game:** the 3DS axis order and signs. The code has a
`TODO(verify)` at that spot. Turn right and check the view turns right.

---

## 3. Microphone: `mic:u` → `hle_mic_sdl.c`

**What Face Raiders does with it:** unknown. The Phase 3 logs will tell us
whether it calls mic:u at all. Many 3DS games open the mic for a minor feature
(blowing, shouting). If Face Raiders never calls it, skip this.

| 3DS command | ID | Our function | PC behaviour |
|---|---|---|---|
| MapSharedMem / UnmapSharedMem | 0x0001 / 0x0002 | `hle_mic_map_shared` | Remember where the game's buffer is |
| StartSampling | 0x0003 | `hle_mic_start` | Start the PC mic (`SDL_OpenAudioDevice(..., iscapture=1, ...)`) and set up resampling from 48000 Hz to the 3DS rate (about 32730/16360/10910/8180 Hz) with `SDL_AudioStream` |
| StopSampling / IsSampling | 0x0005 / 0x0006 | `hle_mic_stop` / `hle_mic_is_sampling` | |
| GetBufferFullEvent | 0x0007 | return value of `hle_mic_tick` | Signal when the ring buffer wraps |
| SetGain | 0x0008 | `hle_mic_set_gain` | Simple volume |
| SetPower, SetClamp, SetIirFilterMic | 0x000A, 0x000D, 0x000C | *accept and ignore* | |

Samples go into the shared block as PCM8 or PCM16 (signed or unsigned), and the
current write position goes in the block's last 4 bytes. If no microphone is found,
the stub feeds silence so the game doesn't hang waiting.

Windows will ask for microphone permission the first time
(Settings → Privacy & security → Microphone → "Let desktop apps access your microphone").

---

## Building and testing the stubs

In the **MSYS2 UCRT64** terminal (installed in GUIDE.md, Phase 1):

```bash
cmake -S stubs -B build/stubs -G Ninja
cmake --build build/stubs
./build/stubs/stub_smoke.exe
```

You should see `ALL CHECKS PASSED`. (We tested this on Linux with SDL 2.30; the
Windows run hasn't been tried yet.)
