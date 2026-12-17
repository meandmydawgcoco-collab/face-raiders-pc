# Handoff brief: LittleBigPlanet 1 (PS3) → native Windows 11, published on GitHub

**For:** the next AI assistant working on this. **Written:** 2026-12-17.
**User:** zero coding experience. Plays on a **ROG Xbox Ally X** (Windows 11, 1920×1080, built-in Xbox-style controller).
**Previous success:** the same user and an assistant already shipped a working Face Raiders (3DS) port in
`meandmydawgcoco-collab/face-raiders-pc`: a patched runtime, setup scripts, a one-click launcher, MIT license,
and a GitHub Releases download. Reuse that playbook (section 9).

---

## 1. What "making this game" means here, and what it must not mean

- **This is a static recompilation port.** The user supplies their **own** copy of LittleBigPlanet 1.
  The port translates that copy's PS3 machine code into C/C++ and builds a Windows program **on the user's PC**.
- **Never** recreate, redraw, re-record or ship any of the game's assets, levels, characters, music or text,
  and never write a "LittleBigPlanet clone" from scratch. If the user asks for that, offer an original
  game with its own name and look instead.
- **Never** commit or upload game files, decrypted EBOOTs, `.rap` licenses, firmware (`PS3UPDAT.PUP`),
  console keys, saves, or **generated/lifted code** (it's a translation of Sony's code). The repo holds
  tools, patches, scripts and docs only. Copy the Face Raiders `.gitignore` approach.
- PSN online servers for LBP1 are long gone. Community servers exist (e.g. `LittleBigRefresh/Refresh`),
  but online is **out of scope** until offline play is solid.

---

## 2. Read this before writing any code: LBP1 already has ports

Recompiled LittleBigPlanet ports already exist, as of 2026-12-17:

| Project | Target | Game version it needs | Built on | Status (per its README) |
|---|---|---|---|---|
| [samuelMadureira23/lbp-port](https://github.com/samuelMadureira23/lbp-port) | **Windows 10/11 x64, Direct3D 12** | **US PSN copy, NPUA80472** (+ your `.rap`). **Disc does not work, not even as ISO.** Launcher updates to 01.30 and decrypts EBOOT itself | ps3recomp | "In development, playable." Tested: boot, intro, Pod, level map, *First Steps*. Other levels unchecked. 30 fps only. No DLC/mods/trophies. Known visual bugs. **MIT. Does not accept code PRs** (issues only) |
| [benjidotsh/LittleBigRecomp](https://github.com/benjidotsh/LittleBigRecomp) | macOS arm64, Metal | **EU disc BCES00141 v02.00**, ISO + decrypted EBOOT | ps3recomp fork (`lbp` branch of benjidotsh/ps3recomp) | Boots, creates the save, loads the Introduction level "where the game is live." 30 fps. FMOD DSP plugins run on the SPU interpreter. "AI-assisted." License not stated |
| [colourdad/lbp-recomp-mac](https://github.com/colourdad/lbp-recomp-mac) | macOS | not stated | ps3recomp | README only, no code |

Related, but not LBP1 on PS3: `zeropaulsy/ps3recomp-lbp2` (LBP2), `multipilled/lbv` (LBP Vita),
`sethlikepie/littlebigplanet3-pc` (LBP3 PS4), `Jstar269/LBP-PSP-Decomp` (LBP PSP).

### So the first question to ask the user is: **which copy do you own?**

| User owns | Recommended route |
|---|---|
| **US PSN digital (NPUA80472)** with its `.rap` | **Route A:** just use `lbp-port` (download its release zip, run `LBP Launcher.exe` → PREPARE → PLAY). Only build our own repo if the user wants features it lacks (60 fps, widescreen tweaks, Ally X tuning). Then **fork it** (MIT allows this with credit), since it doesn't take PRs |
| **EU disc BCES00141** | **Route B:** port LittleBigRecomp's work (macOS) to Windows on ps3recomp's D3D12 backend. Check LittleBigRecomp's license first. With no license file, you may read it for ideas but **must not copy its code**. Ask its author, or reimplement |
| **US disc (likely BCUS98148, verify)** or any other version | **Route C:** a fresh port on ps3recomp, using the two projects above as maps of where problems will be. Hardest route |

Also ask: game update version installed, whether they have a PS3 with custom firmware or RPCS3 installed
(useful for decrypting, and as a reference to compare behaviour against), and any DLC they own.

---

## 3. The toolchain: ps3recomp

- **Repo:** [sp00nznet/ps3recomp](https://github.com/sp00nznet/ps3recomp). **MIT.** About 790 stars, very active,
  latest release v0.20.0 (Nov 2026). Release SDK zips are named `ps3recomp-<version>-win-x64.zip`.
- **Contribution rule that binds us too:** "Don't port code from GPL projects. RPCS3 is GPL-2.0."
  You may **read** RPCS3 to understand behaviour, but don't paste its code into an MIT project.
- **What it does:** lifts PPU code to C++, lifts SPU programs to C++ (plus an SPU interpreter fallback),
  and replaces PS3 system modules with HLE ("high-level emulation") implementations.
  Graphics: **D3D12 on Windows** (the reference backend), Metal on macOS, Vulkan opt-in on Linux.
  Audio: cellAudio → WASAPI. Input: cellPad → XInput (so the Ally X's controller just works).
- **README says still "Partial":** cellSpurs, cellVdec, cellAdec, cellDmux, cellAtrac, cellAdecAtrac3p.
  **Stubs:** cellCamera, cellGem (PlayStation Move), cellUsbd. LBP1 leans on **SPURS** (job system across SPUs)
  heavily, and that's where LittleBigRecomp reports trouble (FMOD DSP plugins). Expect most bugs there.
- **Prerequisites (BUILDING.md):** CMake 3.20+, Python 3.10+, a C17/C++20 compiler (**clang-cl recommended** on Windows),
  Ninja.
- **Commands (from its docs, verbatim):**
  ```
  git clone https://github.com/sp00nznet/ps3recomp.git
  cd ps3recomp
  cmake -B build -G Ninja -DCMAKE_C_COMPILER=clang-cl -DCMAKE_CXX_COMPILER=clang-cl
  cmake --build build

  python tools/ppu_loader.py /path/to/EBOOT.ELF -o out/
  python tools/ppu_lifter.py /path/to/EBOOT.ELF --functions out/EBOOT.functions.json --hle-stubs out/EBOOT.imports.json --output templates/project/recompiled/
  python tools/gen_hle_nids.py --all --out templates/project/recompiled/ppu_hle_nids.cpp
  cd templates/project
  cmake -B build -G Ninja
  cmake --build build
  ```
  Tests: `cmake -S . -B build-tests -G Ninja -DPS3RECOMP_BUILD_TESTS=ON`, `cmake --build build-tests`,
  `ctest --test-dir build-tests --output-on-failure`.
- **Re-read ps3recomp's README, GETTING_STARTED.md and MODULE_STATUS.md before starting.** These commands change between releases.
- **Alternative:** [vs-sr-dev/ps3kit](https://github.com/vs-sr-dev/ps3kit) (MIT; SDL3 + OpenGL 4.5; Windows via MSYS2 clang).
  Smaller and newer, with no LBP work. Only worth it if ps3recomp blocks you.

---

## 4. PS3 basics the work depends on (short)

- **PPU:** one 64-bit **big-endian** PowerPC core (2 hardware threads). Games use 32-bit pointers. Every memory
  access the lifted code does needs byte-swapping on x86 (ps3recomp handles this).
- **SPUs:** 6 usable vector co-processors, each with 256 KB local store, fed by DMA. LBP1 runs physics, audio
  (FMOD) and other jobs there through **SPURS**. SPU programs can be uploaded and **relocated at run time**,
  which static lifting can't fully predict. That's why an interpreter fallback exists.
- **RSX:** the GPU (NVIDIA-derived). The game writes **command buffers** through `cellGcmSys`, and the backend
  translates them to D3D12. Shader programs (vertex/fragment microcode) must be translated too.
  The rendering bugs both ports report (unpainted surfaces, glow colour, wedge artifacts, clears ignoring scissor)
  live here.
- **Files:** `EBOOT.BIN` is an encrypted SELF. You need a decrypted ELF. Game data lives in
  `PS3_GAME/USRDIR/`. Saves go through `cellSaveData`.
- **Decrypting the user's own EBOOT:** lbp-port's launcher does it (with the user's `.rap`). For a disc copy,
  the common route is RPCS3's *Utilities → Decrypt PS3 Binaries*, or a PS3 with custom firmware.
  Never ship keys or decrypted output.

---

## 5. Suggested plan with "done when" checks (Route B/C)

1. **Repo skeleton** (`lbp1-pc`): README, GUIDE.md (beginner steps), `.gitignore` blocking game/generated files,
   MIT LICENSE plus third-party notices (ps3recomp MIT). *Done when:* `git status` can never show game files.
2. **Pin the version:** record serial, update version and **SHA-256 of the decrypted EBOOT.ELF** in
   `docs/VERSION.md`. Add a script that refuses other hashes. *Done when:* the hash check passes on the user's file.
3. **Build ps3recomp's runtime** on the Ally X (clang-cl + Ninja) and run its tests. *Done when:* `ctest` passes.
4. **Lift LBP1:** loader → lifter → NIDs → build. *Done when:* the `.exe` links. Log the function count and unresolved imports.
5. **Boot:** fix crashes in order: HLE module gaps → SPURS → RSX. Compare against RPCS3 logs from the same
   game for "what should happen" (read only, no code copying). *Done when:* the intro plays.
6. **Playable milestones:** Pod → level map → *First Steps* finished → save/load → quit and resume.
   Keep a `docs/STATUS.md` table like lbp-port's "tested / known issues."
7. **Ally X polish:** 1080p 16:9 output (LBP1 natively supports 16:9), controller prompts, build parallelism
   capped (lbp-port says about 2 GB RAM per compiler process, so cap Ninja jobs, e.g. `-j4`, if RAM is short).
8. **Optional:** 60 fps (game logic may be tied to 30 fps, so test physics carefully), widescreen UI, Refresh server online.

For **Route A** (forking lbp-port), steps 1, 6, 7 and 8 still apply. The launcher already handles 2–5.

---

## 6. Things that will go wrong (and where to look)

- **Hangs at boot or in levels:** SPURS event flags or workloads. ps3recomp has a known SPURS `EventFlagWait`
  boot hang in another game (v0.18–0.19). Check whether newer releases fixed it.
- **No sound or crackling:** FMOD SPU DSP plugins relocated at run time (LittleBigRecomp notes they fall back to the SPU interpreter).
- **Cutscenes or videos:** cellVdec/cellAdec/cellDmux are "Partial." LittleBigRecomp lifts **Bink** on SPU.
- **Graphics:** RSX state translation. Look first at depth/stencil clear + scissor, blend/glow, and texture upload races
  (the "unpainted about 1 run in 10" bug in lbp-port looks like a race).
- **Build too slow or out of memory** on the handheld: lower parallel jobs, close other apps, plug in power.

---

## 7. Rules for working with this user

- No coding experience. Give **numbered, copy-paste** steps, say which window to type in
  (PowerShell vs anything else), and explain what each step does in one sentence.
- Do the hands-on work yourself when you run on their PC (Claude desktop app / Claude Code locally).
  Ask before installing software or changing system settings.
- When something fails, ask for the **full** error text and the step number.
- Be honest about status: say "boots to X" rather than "works."
- Commit only on a branch. Don't open pull requests unless asked. End commits with the attribution trailer the session gives you.

---

## 8. Facts to verify rather than trust

These come from READMEs read on 2026-12-17 and move fast: each project's status and known bugs,
ps3recomp's module table and commands, lbp-port's "no code PRs" rule, the LittleBigRecomp license,
the US disc serial (BCUS98148 is our best recollection, so check it), and Ally X RAM/CPU.

---

## 9. Publishing on GitHub (the Face Raiders playbook)

1. Create a private repo (e.g. `lbp1-pc`) and push the skeleton. Make it public only when the user says so.
2. **License:** MIT for our code. Keep upstream license texts (ps3recomp MIT, lbp-port MIT if forked) in `licenses/`.
3. **README must say:** unofficial, not affiliated with Sony/Media Molecule, bring your own copy (exact serial and version),
   no game files included, what's tested, and known issues.
4. **One-click launcher**, as Face Raiders had (`Play Face Raiders.exe`, a small Rust program in `launcher/`): asks once for the
   user's game folder or `.pkg`/`.rap`, checks the EBOOT hash, installs or finds the toolchain (winget), runs the lift and build,
   then starts the game. Builds happen on the user's PC, so the release zip holds **only our tools**.
5. **GitHub Actions:** build the launcher and run tool tests on `windows-latest`. **Never** put game files in CI.
6. **Releases:** tag `v0.1.0`, attach `lbp1-pc-v0.1.0-win-x64.zip` plus `SHA256SUMS.txt`, and write release notes with the status table.
7. **Issue template** asking for logs, and warning people never to attach game files, licenses, or saves.

---

## Sources

- https://github.com/samuelMadureira23/lbp-port
- https://github.com/benjidotsh/LittleBigRecomp
- https://github.com/colourdad/lbp-recomp-mac
- https://github.com/sp00nznet/ps3recomp (README, docs/BUILDING.md, CONTRIBUTING.md)
- https://github.com/vs-sr-dev/ps3kit
- https://github.com/LittleBigRefresh/Refresh
- Face Raiders port (reference playbook): https://github.com/meandmydawgcoco-collab/face-raiders-pc
