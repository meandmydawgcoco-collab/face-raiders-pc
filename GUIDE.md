# Face Raiders on PC: a beginner's guide

This guide assumes **zero coding experience**. Every step says what to click or type,
and why. Take it one phase at a time. You don't need to understand everything
before you start.

**Goal:** run Face Raiders (Nintendo 3DS) natively on Windows 11 on a ROG Xbox Ally X,
in 16:9 widescreen, using **static recompilation**.

---

## Read this first: what to expect

- **It works.** Face Raiders boots and plays at full speed in real 16:9 on a
  ROG Xbox Ally X. That needs a **patched Zakuro**, which this repo builds for you (Phase 4).
  The stock Zakuro release crashes at boot.
- **BRING YOUR OWN GAME.** You need your own decrypted copy, dumped from your own 3DS (Phase 3).
- The tools are still work in progress, so expect the odd rough edge.
- You can ask Claude (or another assistant) for help at any step. Paste the exact
  error message, and mention which phase and step you're on.

## The law and the rules (please don't skip)

- Only use a copy of Face Raiders **dumped from your own 3DS**. This repo will never
  contain game files, and you must **never upload them**: no ROMs, no `code.bin`,
  no generated C code, no compiled game libraries. Both upstream projects ask for this.
- The `.gitignore` in this repo blocks the common game file types, so they don't
  get uploaded by accident.

---

## What "static recompilation" means (2-minute version)

A 3DS runs programs written for its **ARM** processor. Your PC has an **x86-64**
processor, which speaks a different language.

- An **emulator** translates the game *while you play*, which takes a lot of work every frame.
- A **static recompiler** translates the game's program **once, in advance**, into
  C source code. A **compiler** then turns that C into a normal Windows program.
  It's like translating a whole book once, instead of interpreting it aloud
  every time someone reads it.

The game also asks the 3DS's **system services** for things, like "give me a camera
picture" (`cam:u`), "how is the console tilted?" (`hid:USER`) and "what does the mic
hear?" (`mic:u`). On PC, something else has to answer those questions. That's the
**runtime**.

**Our toolchain** (why we chose it: `docs/RESEARCH.md`):

| Piece | Job |
|---|---|
| **fearkov/3dsrecomp** | The recompiler. Turns Face Raiders' ARM code into C, then into a library |
| **fearkov/zakuro** | The runtime. Loads that library, draws graphics, plays sound, and answers camera/motion/mic requests |
| **This repo** | The Zakuro patch Face Raiders needs, scripts to build and set it up, and notes |

---

## Phase 0: Words you'll see

- **Terminal:** a window where you type commands. Press Enter to run one.
- **Repository (repo):** a project folder tracked by **Git**, which remembers every change.
- **Clone:** download a repo to your computer.
- **Compile / build:** turn source code into a program you can run.
- **Dump:** copy a game off your own console into a file.
- **Title ID:** a 16-character code that identifies each 3DS program.
- **HLE / stub:** PC code that pretends to be a 3DS system service.
- **Override:** a small hand-written C function that replaces one of the game's functions.

---

## Phase 1: Install the tools (on the ROG Xbox Ally X)

The Ally X runs normal Windows 11, so these all install like on a desktop.
Plug in a keyboard and mouse (or dock it) for this part. It makes life much easier.

### 1.1 Open a terminal

Press **Start**, type `Terminal`, and open **Terminal** (Windows Terminal / PowerShell).

### 1.2 Install the basics with `winget`

`winget` is Windows' built-in app installer. Copy each line, paste it in the terminal
(right-click pastes), press Enter, and accept any prompts:

```powershell
winget install --id Git.Git -e
winget install --id Rustlang.Rustup -e
winget install --id MSYS2.MSYS2 -e
winget install --id Microsoft.VisualStudioCode -e
```

- **Git** downloads and tracks code.
- **Rustup** installs **Rust**, the language 3dsrecomp and Zakuro are written in.
  If its installer offers to install the "Visual Studio C++ build tools", say **yes**.
  Rust on Windows needs them.
- **MSYS2** gives us **gcc** (a C compiler), which 3dsrecomp needs on Windows,
  plus CMake, Ninja and SDL2 for our stubs.
- **VS Code** is a friendly text editor for reading and changing files.

**Close the terminal and open a new one** so Windows notices the new programs.

### 1.3 Set up MSYS2

Press **Start**, type `MSYS2 UCRT64`, and open it. (It must be **UCRT64**, not one of
the other MSYS2 entries.) Type:

```bash
pacman -Syu
```

If it asks to close the window, do that, reopen **MSYS2 UCRT64**, and run `pacman -Syu` again. Then:

```bash
pacman -S --needed mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-ninja mingw-w64-ucrt-x86_64-SDL2
```

Press Enter to accept the defaults, then `Y` to install.

### 1.4 Let Windows find gcc

3dsrecomp runs from normal PowerShell, so PowerShell needs to find gcc.

1. Press **Start**, type `environment variables`, and open **Edit the system environment variables**.
2. Click **Environment Variables…**, select **Path** under *User variables*, and click **Edit**.
3. Click **New** and add `C:\msys64\ucrt64\bin`. Click **OK** three times.
4. Open a new PowerShell and type `gcc --version`. You should see a version number.

### 1.5 Check everything

From PowerShell, in this repo's folder (see Phase 2), run:

```powershell
powershell -ExecutionPolicy Bypass -File scripts\check-setup.ps1
```

It lists each tool with **OK** or **MISSING**. Fix any MISSING item before moving on.

---

## Phase 2: Get this repo onto the Ally X

In PowerShell:

```powershell
cd $HOME\Documents
git clone https://github.com/meandmydawgcoco-collab/face-raiders-pc.git
cd face-raiders-pc
code .
```

The last line opens the folder in VS Code. Here's what's inside:

```
GUIDE.md               ← you are here
README.md              short project summary
zakuro-patch/          our changes to Zakuro (widescreen, aiming, saves)
scripts/               build Zakuro, set up Face Raiders, check your tools
dumps/                 put YOUR game dump here (Git ignores it, so it never uploads)
docs/                  research notes
stubs/, overrides/     earlier experiments, not needed to play
```

---

## Phase 3: Dump Face Raiders from your 3DS

Face Raiders isn't on a cartridge. It's installed in the 3DS's internal memory.
You'll need a 3DS with custom firmware, which lets you run the dumping tool **GodMode9**.

1. If your 3DS isn't set up for homebrew yet, follow **https://3ds.hacks.guide** exactly.
   It's the community-standard guide. Follow it carefully, since mistakes can damage
   the console.
2. In GodMode9, find Face Raiders among the system titles in SysNAND and use the
   option to build a **decrypted** CIA or dump its contents. GodMode9's menu wording
   changes between versions, so search "GodMode9 dump system title" if you're unsure.
3. Copy the file to your PC, rename it something simple like `faceraiders.cia`,
   and put it in this repo's `dumps/` folder.
4. **Decrypted** matters: Zakuro says "To play you need a decrypted ROM." If Zakuro
   won't open a `.cia`, convert it to a decrypted `.cxi` or `.3ds` with a tool such
   as **ctrtool**/**makerom** (from the 3DS homebrew scene). Ask for help with the
   exact error if you get stuck here.
5. Write down Face Raiders' **Title ID**. GodMode9 and Zakuro both show it. You'll use it later.

> Some games also need **system files** (shared fonts, Mii data). If Zakuro
> complains about a missing system archive, dump those from your console too.
> 3ds.hacks.guide and Zakuro's docs cover this.

---

## Phase 4: Build the patched Zakuro

The stock Zakuro release stops at boot with Face Raiders: the game asks for save data
and a DSi photo folder that stock Zakuro doesn't handle. This repo's patch fixes that,
and adds aiming, widescreen and the other extras.

1. From PowerShell, in this repo's folder, run:

   ```powershell
   powershell -ExecutionPolicy Bypass -File scripts\build-zakuro.ps1
   ```

   It downloads Zakuro v0.2.33 into a `zakuro\` folder, applies `zakuro-patch\face-raiders.patch`,
   and builds it. The first build takes several minutes. When it's done, it prints
   where `zakuro.exe` is: `zakuro\target\release\zakuro.exe`.
2. Run Zakuro once and close it, so it creates its settings. Then run the one-time setup:

   ```powershell
   powershell -ExecutionPolicy Bypass -File scripts\setup-face-raiders.ps1
   ```

   It creates a piece of shared save data a real 3DS already has (without it the game
   stops with error `0xC8A04554`). It also gives Face Raiders its own settings: top
   screen only, 16:9 and 5x resolution.

**If it crashes:** Zakuro writes a log to `%APPDATA%\zakuro\zakuro.log`. Copy the
lines near the end and ask for help.

---

## Phase 5: Recompile Face Raiders

Now the real thing. In PowerShell:

### 5.1 Install the recompiler

```powershell
cargo install --git https://github.com/fearkov/3dsrecomp --locked recomp3ds
```

This downloads and builds 3dsrecomp. It takes a few minutes. The program it installs is called `3dsrecomp`.

### 5.2 Analyse, then build

```powershell
3dsrecomp analyze dumps\faceraiders.cia
3dsrecomp build   dumps\faceraiders.cia
```

- `analyze` finds all the functions in the game's code and reports how many it understood.
- `build` turns them into C, compiles that with gcc, and saves a library that Zakuro
  picks up automatically. Zakuro says this takes "around ten minutes".
  The output tells you where the library went.

### 5.3 Run it

Open the game:

```powershell
zakuro\target\release\zakuro.exe dumps\faceraiders.cia
```

It should run at full speed.
Anything that wasn't recompiled still runs through the interpreter, so it keeps working,
just slower.

### 5.4 Later: our own fixes

When we write overrides (Phase 8), the build command becomes:

```powershell
3dsrecomp build dumps\faceraiders.cia --overrides overrides
```

### 5.5 Later: a standalone Face Raiders .exe

Once everything works, 3dsrecomp can wrap the game into its own program:

```powershell
3dsrecomp port dumps\faceraiders.cia faceraiders-port
cd faceraiders-port
cargo build --release
```

**Don't commit `faceraiders-port/` to Git.** It contains generated game code. The `.gitignore` already blocks it.

---

## Phase 6: Camera, gyroscope and microphone on Windows

These three "services" are what make Face Raiders *Face Raiders*. Full details are in
**`docs/SERVICE_STUBS.md`**. Here's the plain-English version:

| On the 3DS | Service | On the PC (Zakuro, today) | Our SDL2 stub (`stubs/`) |
|---|---|---|---|
| Inner + outer cameras | `cam:u` | Webcam or still picture | Test pattern + `.bmp` picture. Webcam needs SDL3 or Media Foundation |
| Gyroscope + accelerometer (aiming by turning) | `hid:USER` | Simulated from a "tilt" input | Real controller gyro → right stick → mouse |
| Microphone | `mic:u` | Implemented (WAV/noise sources seen; live mic unconfirmed) | PC microphone via SDL2 audio capture |

**Use Zakuro's versions first.** Our stubs matter if Face Raiders needs something
Zakuro doesn't do (for example, **real gyro aiming with a DualSense**), or when we build
a standalone version.

### Test the stubs (optional, but a great first "I built something!")

In **MSYS2 UCRT64**, go to the repo. Your Windows `Documents` folder lives under
`/c/Users/<your name>/Documents`:

```bash
cd /c/Users/$USERNAME/Documents/face-raiders-pc
cmake -S stubs -B build/stubs -G Ninja
cmake --build build/stubs
./build/stubs/stub_smoke.exe
```

If it ends with **`ALL CHECKS PASSED`**, your C toolchain and SDL2 work.

### ROG Xbox Ally X hardware notes

- **Camera:** as far as we know, the Ally X has no built-in webcam. Plug in a
  USB webcam, or use a still photo for the "take a picture of a face" step.
- **Gyro:** the patched Zakuro reads the Ally X's own motion sensor through Windows,
  so you can aim by moving the handheld. It's on by default. Turn it off, or change
  its sensitivity, under *Settings → Controls → Aiming*. The **right stick** aims too.
- **Microphone:** the Ally X has built-in mics. Allow access in
  *Settings → Privacy & security → Microphone*.

---

## Phase 7: Screens and controls

The 3DS has **two screens**: the top one is 400×240 (in 3D) and the bottom one is
320×240 (touch). Your Ally X has one 1920×1080 screen.

- The setup script shows **only the top screen**, in 16:9. **Click the right stick**
  to show the bottom (touch) screen small in the lower right corner, and click again to hide it.
  You can touch it there with the Ally X's touchscreen or the mouse.
- **F9** changes the screen layout and **F10** swaps to the bottom screen.
- **Resolution** (*Settings → Graphics*, or the game's own settings) draws the 3D
  sharper, up to 8x. The setup script picks 5x, which suits a 1080p screen.
  Lower it if the game stutters.
- **Aiming:** *Settings → Controls → Aiming* has the stick speed, the gyro on/off switch
  and sensitivity, and **"Turn the other way"** checkboxes for each direction.
  **F7** cycles through flipped directions too (shown in the window title).
- 3D (stereoscopic) is turned off. You'll see one eye's view.

---

## Phase 8: 16:9 widescreen

The 3DS top screen is **5:3** (400÷240 = 1.667). Your screen is **16:9** (1.778).
That's only about 7% wider, so the bars are thin. Three options, easiest first:

### Option A: Pillarbox (easy, do this first)
Keep the original shape, with thin black bars left and right. Pick a layout in Zakuro
that shows only the top screen, scaled to fit. Zero risk.

### Option B: Stretch (easy, slightly squashed)
Stretch the 5:3 picture to 16:9. Everything looks about 7% wider. Many people don't notice.
Use it if Zakuro's layout options offer it.

### Option C: Real widescreen (done, and on by default)

**The patched Zakuro does this for you.** With the top screen set to 16:9, it spots
the game's 3D camera lens (its projection) on its way to the graphics chip and widens it,
so you see more of the room at the sides. Menus and the HUD use a flat 2D projection, so
they're left alone. To turn it off, untick **"Draw the 3D wider to fill a wide top
screen"** in *Settings → Graphics*.

The rest of this section is how you'd do it by changing the game's own code instead.
We tried that first. The 400×240 numbers in Face Raiders' code turned out to be the
HUD's, not the 3D camera's.

#### By hand, in the game's code
Make the game **render a wider view**, so you see more of the world instead of stretching it.
This needs a change to the game's own code, because the game builds its 3D "camera
lens" (the **projection matrix**) using the 5:3 shape.

The plan:

1. **Find the aspect-ratio number in the game's code.** Games usually store it as a
   decimal number ("float"). Search the dumped `code.bin` for:
   - `5/3 = 1.6667`, stored as the bytes `55 55 D5 3F`, or
   - because the 3DS top screen is physically mounted sideways, sometimes the flipped
     value `3/5 = 0.6`, stored as `9A 99 19 3F`.

   A free reverse-engineering tool called **Ghidra** makes this much easier, since
   it shows where each number is used. (`3dsrecomp analyze` output helps too.)
2. **Change it to 16:9:** `16/9 = 1.7778`, stored as `39 8E E3 3F`
   (or `9/16 = 0.5625`, stored as `00 00 10 3F`, for the sideways version).
3. **Two ways to apply the change:**
   - **Easiest:** a small patch file `code.ips` placed in Zakuro's
     `mods/<Title ID>/` folder. Zakuro applies it when the game starts. No recompiling needed
     to try a value.
   - **Proper:** a C **override** in `overrides/` that replaces the function that builds
     the projection. See `overrides/README.md` for the format. Then rebuild with
     `--overrides overrides` (Phase 5.4).
4. **Make the window 16:9.** Set Zakuro's top-screen layout or resolution so the game's
   render isn't squeezed back to 5:3. (Whether Zakuro supports a custom 16:9 top screen
   needs checking. If it doesn't, this becomes a small Zakuro change.)
5. **Face Raiders–specific catch:** the background is the **live camera feed**. A 4:3
   camera picture won't fill a 16:9 view. Fix it by feeding a 16:9 webcam image and
   drawing it full-width behind the game (see `docs/SERVICE_STUBS.md` → "Widescreen tie-in").
6. **Check the edges.** Wider views can show things the developers never meant to be
   seen (enemies popping in at the sides, menus cut off). Menus and the HUD usually
   use a separate 2D projection, so leave that one alone.

Another fan port (Super Mario 3D Land Recompiled) shows this can work: it offers
5:3, 16:9 and 21:9 on Windows with no stretching.

---

## Phase 9: Saving your progress with Git

After any change you want to keep (notes, overrides, stubs), run this from the repo folder:

```powershell
git status                 # shows what changed. Check NO game files are listed!
git add GUIDE.md docs overrides stubs
git commit -m "Describe what you changed"
git push
```

If `git status` ever shows a `.3ds`, `.cia`, `.cxi`, `.bin`, `.dll`, `.so` or anything in
`dumps/`, **don't add it**.

---

## Troubleshooting

| Problem | Try |
|---|---|
| `'gcc' is not recognized` | Redo Phase 1.4, then open a **new** terminal |
| `'cargo' is not recognized` | Reopen the terminal. If it still fails, rerun the Rustup installer |
| Cargo errors about `link.exe` | Install the Visual Studio C++ build tools (`winget install Microsoft.VisualStudio.2022.BuildTools`, then choose "Desktop development with C++") |
| Zakuro says the ROM is encrypted | Redo Phase 3 and make sure the dump is **decrypted** |
| Game boots but the camera is black | Check *Settings → Privacy & security → Camera*. Try another webcam or a still image |
| Game stops at boot with `0xC8A04554` | Run `scripts\setup-face-raiders.ps1` (Phase 4) with Zakuro closed |
| Game stops at boot with `0xE0C04702` or "unimplemented" | You're on the stock Zakuro. Use the patched one from Phase 4 |
| Aiming doesn't move | Check *Settings → Controls → Aiming*: the gyro switch, sensitivity and stick speed |
| Aiming goes the wrong way | Tick that direction's **"Turn the other way"** box in *Settings → Controls → Aiming* |
| The picture is stretched | Check the top screen shape is 16:9 and **"Draw the 3D wider"** is ticked in *Settings → Graphics* |
| Anything else | Copy the **whole** error text and ask for help, saying which phase you're on |

## Where things come from

- fearkov/3dsrecomp: https://github.com/fearkov/3dsrecomp
- fearkov/zakuro (MIT): https://github.com/fearkov/zakuro
- nathsou/3dsrecomp (EUPL-1.2, macOS/Linux only, used as a design reference): https://github.com/nathsou/3dsrecomp
- 3DS hardware/service documentation: https://www.3dbrew.org
- 3DS homebrew setup: https://3ds.hacks.guide
