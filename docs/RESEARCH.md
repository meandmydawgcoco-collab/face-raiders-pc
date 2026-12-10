# Research: 3DS static recompilers (December 2026)

This page records what we found when choosing tools. Everything here comes from
each project's README or source code as it was on 2026-12-10. These projects
change fast, so check again before relying on a detail.

## The short version

| Project | What it is | Windows? | License | Camera / motion / mic | Notes |
|---|---|---|---|---|---|
| **[fearkov/3dsrecomp](https://github.com/fearkov/3dsrecomp)** | Turns a game's ARM code into C, then into a library | **Yes**, with MinGW-w64 gcc (MSYS2 or WinLibs) | Not stated in the repo | Not handled here; the runtime (Zakuro) handles them | Written in Rust. WIP. Accepts hand-written C "overrides" |
| **[fearkov/zakuro](https://github.com/fearkov/zakuro)** | The runtime that loads 3dsrecomp's output (also works as a normal emulator) | **Yes**, prebuilt releases | MIT | **cam:u, mic:u and hid motion are all implemented** in `crates/zakuro-core/src/services/` | Per-game resolution and screen layout settings; `mods/<title ID>/` folder for patches |
| [nathsou/3dsrecomp](https://github.com/nathsou/3dsrecomp) | Full "native port" pipeline: ARM → C plus replacement services | **No** (macOS, Linux, iOS) | EUPL-1.2 | Camera **not supported** (stated in README); mic/motion not stated | Python + CMake + clang + **SDL3**. Good design reference |
| [Producdevity/ctr-recomp](https://github.com/Producdevity/ctr-recomp) | Ahead-of-time recompiler run by Azahar in place of its JIT | Not checked | Not checked | Uses Azahar's services | Listed for completeness |

Many per-game ports (Super Mario 3D Land, Luigi's Mansion 2, Pilotwings Resort, SMT IV, and others)
build on these. `Invictus-potens/smt4-recomp`, for example, says it builds on fearkov/3dsrecomp + fearkov/zakuro.
`Okxmir/super-mario-3d-land-recompiled` shows a working **16:9 mode on Windows**
(F7 cycles 5:3 / 16:9 / 21:9). It doesn't say which recompiler it uses.

## Decision

**Use fearkov/3dsrecomp + fearkov/zakuro.** It's the only pair we found that
officially supports Windows, and Zakuro already implements the three services
Face Raiders depends on most. That turns the job from "write a camera, gyro and
mic system from scratch" into "get the game booting, then fix what breaks".

The SDL2 stubs in `stubs/` are kept as:
1. a blueprint, if we later make a standalone `.exe` that doesn't use Zakuro's runtime, and
2. a reference for each service's behaviour when we debug or improve Zakuro's versions.

## What Zakuro already does (from its source)

- **hid:USER motion** (`services/hid.rs`): Enable/DisableAccelerometer (0x0011/0x0012),
  Enable/DisableGyroscopeLow (0x0013/0x0014), raw-to-dps coefficient 14.375 (0x0015).
  Motion is computed from a "tilt" input, the same way Citra emulated motion. It does
  **not** read a real controller gyro yet. That's a possible improvement for us.
- **cam:u** (`services/cam.rs`): StartCapture, StopCapture, SetSize, SetOutputFormat,
  Activate, FlipImage, SetReceiving and more. Pictures come from a host webcam
  (the `nokhwa` crate, Media Foundation on Windows) or a still image.
  Stereo calibration and some image-quality calls return fixed values.
- **mic:u** (`services/mic.rs`): MapSharedMem, StartSampling, StopSampling, gain,
  PCM8/PCM16 signed/unsigned encodings. The sources we saw were a looping WAV and
  white noise. We didn't confirm whether a live PC microphone is wired up.
- Windowing/input/audio use **winit, gilrs and cpal**, not SDL.

## Open questions about Face Raiders specifically

- **Nobody lists it as tested.** Zakuro's COMPATIBILITY.md has 36 games and no
  built-in system apps. Face Raiders comes pre-installed on the console's internal
  memory (NAND), not on a cartridge, so it may behave differently from retail games.
- Which services it really calls (especially mic:u, and whether it uses the two
  outer cameras for 3D). Phase 3 of the guide finds this out from logs.
- Whether it needs system files (fonts, Mii data) the way some games do.
