# face-raiders-pc

**Face Raiders** (Nintendo 3DS) running natively on **Windows 11**, using static
recompilation. Built and tested on a ROG Xbox Ally X.

> ## 🎮 BRING YOUR OWN GAME
>
> **This repo contains no game files, and it never will.** No ROMs, no CIAs, no
> `code.bin`, no generated code, no compiled game libraries.
>
> You need your **own** decrypted Face Raiders, dumped from **your own** 3DS.
> The steps are in [GUIDE.md](GUIDE.md). Please don't ask for game files, and don't
> upload them anywhere, including issues and pull requests.

## What works

- **Boots and plays** at full speed, recompiled ahead of time with
  [fearkov/3dsrecomp](https://github.com/fearkov/3dsrecomp) and run on a patched
  [fearkov/zakuro](https://github.com/fearkov/zakuro).
- **Real 16:9 widescreen.** The game draws a wider scene instead of a stretched one.
  Menus and the HUD keep their shape.
- **Aiming with either stick** in place of turning the console. The left stick aims
  too, handy for one-handed play; you can turn that off.
- **Aiming by moving the handheld itself** on PCs with a built-in gyroscope (like the
  ROG Ally X), using Windows' own motion sensors.
- **PS4 and PS5 controller gyro:** plug in or pair a DualShock 4 or DualSense and aim
  by moving the controller.
- **Smoother gyro:** slow drift is learnt and taken off while you hold still, small
  shakes are smoothed out, and quick flicks still turn with no lag.
- **Gyro pause:** hold the left stick click to stop the gyro while you move your hands
  or the controller back to the middle, like lifting a mouse.
- **Button icons in the game's text:** "Press Ⓐ", "Ⓑ Back" and the HOME icon show
  properly, instead of a "?".
- **Bottom screen picture-in-picture:** click the right stick to show the touch screen
  small in the lower right corner, and click again to hide it.
- **Upscaling:** draws the 3D at up to 8x the 3DS's resolution. The setup script
  picks 5x, which suits a 1080p screen.
- **Separate invert switches** for the stick and the gyro, left/right and up/down.

## Download (one click)

1. Get the latest zip from the
   [Releases page](https://github.com/meandmydawgcoco-collab/face-raiders-pc/releases)
   and unzip it anywhere.
2. Double-click **Play Face Raiders.exe** and pick your **decrypted** Face Raiders
   (`.cia`, `.3ds`, `.cci` or `.cxi`), dumped from your own 3DS. You can also drag the
   file onto the exe.
3. The first time, it recompiles your game, which takes about 5 to 10 minutes. If the
   free C compiler it needs (gcc, from MSYS2) isn't installed, it offers to install it
   for you. After that it remembers your game, and every later click goes straight to playing.

The zip has the launcher, the patched `zakuro.exe` and
[3dsrecomp](https://github.com/fearkov/3dsrecomp), but nothing from the game.
To build everything yourself instead, follow the quick start below.

## Quick start

1. Install the tools, then dump and decrypt Face Raiders from your own 3DS
   ([GUIDE.md](GUIDE.md), Phases 1–3). Put it in `dumps\`.
2. Build Zakuro with this repo's patch:

   ```powershell
   powershell -ExecutionPolicy Bypass -File scripts\build-zakuro.ps1
   ```

3. Recompile your game:

   ```powershell
   cargo install --git https://github.com/fearkov/3dsrecomp --locked recomp3ds
   3dsrecomp build dumps\faceraiders.cia
   ```

4. One-time setup, with Zakuro closed:

   ```powershell
   powershell -ExecutionPolicy Bypass -File scripts\setup-face-raiders.ps1
   ```

5. Play:

   ```powershell
   zakuro\target\release\zakuro.exe dumps\faceraiders.cia
   ```

## Controls

| Input | Does |
|---|---|
| Right stick or left stick | Aim (look around) |
| Moving the handheld | Aim, on PCs with a gyroscope |
| Moving a PS4 / PS5 controller | Aim, with its gyro |
| Hold left stick click | Pause the gyro, to move your hands back to the middle |
| Right stick click | Show or hide the bottom screen in the corner |
| Touch screen or mouse | The 3DS touch screen (in the corner picture, or with F10) |
| F7 | Flip the aiming directions (shown in the window title) |
| F9 / F10 | Change the screen layout / swap to the bottom screen |
| F11 | Full screen |

Aiming speed, gyro sensitivity, the left stick switch and the invert switches are under
**Settings → Controls → Aiming**. Resolution and widescreen are under **Settings → Graphics**.

## What's in here

```
GUIDE.md                     step-by-step guide, written for beginners
zakuro-patch/                our changes to Zakuro, as a patch (Zakuro is MIT licensed)
scripts/build-zakuro.ps1     downloads Zakuro, applies the patch and builds it
scripts/setup-face-raiders.ps1  save data and settings Face Raiders needs
scripts/check-setup.ps1      checks the tools are installed
launcher/                    source of Play Face Raiders.exe, the one-click launcher
dumps/                       put YOUR game here (Git ignores everything in it)
docs/                        research notes
stubs/, overrides/           earlier experiments, not needed to play
```

## The Zakuro patch

Built against Zakuro **v0.2.33**:

- **Saves:** the old `CreateSystemSaveData` call, and the DSi photo and sound archives
  Face Raiders opens.
- **Motion:** a gyroscope and accelerometer laid out like a real 3DS, with sensible
  calibration. Aiming with either stick, a Windows gyroscope reader for handhelds and
  a PS4 / PS5 controller gyro reader, with drift removal, smoothing and a pause button.
- **Button icons:** the console font's button and HOME icons, drawn for the stand-in font.
- **Widescreen:** on the top screen, a 3D projection is told apart from a flat 2D one
  and widened to match a wider top screen.
- **Bottom screen picture-in-picture** on the right stick's click.

## Credits

- [fearkov/3dsrecomp](https://github.com/fearkov/3dsrecomp) and
  [fearkov/zakuro](https://github.com/fearkov/zakuro) (MIT), which do the heavy lifting.
  Zakuro's license is in `zakuro-patch/LICENSE-zakuro.txt`.
- [Azahar](https://github.com/azahar-emu/azahar), used as the reference for how the
  3DS motion sensors report.
- Face Raiders is © Nintendo. This project is unofficial, and isn't affiliated with or
  endorsed by Nintendo.

## License

[MIT](LICENSE): you're free to use, change and share this project's code, including
in your own projects, as long as you keep the copyright and license notice, which
credits this project. That covers this repo's own work only, not Face Raiders itself.

## Request a feature

Is there something you'd like to see? [Open an issue](https://github.com/meandmydawgcoco-collab/face-raiders-pc/issues/new) and describe it. Feature requests are shared across all of these game ports, and we'll try to add them to every game, not just this one.
