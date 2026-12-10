# face-raiders-pc

An experimental project to run **Face Raiders** (Nintendo 3DS) natively on
**Windows 11** (target device: ROG Xbox Ally X) in **16:9**, using static recompilation.

- **Start here:** [GUIDE.md](GUIDE.md), a step-by-step, beginner-friendly walkthrough.
- Why these tools: [docs/RESEARCH.md](docs/RESEARCH.md)
- Camera / gyroscope / microphone on Windows: [docs/SERVICE_STUBS.md](docs/SERVICE_STUBS.md)

**Toolchain:** [fearkov/3dsrecomp](https://github.com/fearkov/3dsrecomp) (recompiler) +
[fearkov/zakuro](https://github.com/fearkov/zakuro) (runtime), plus our own SDL2
service stubs in `stubs/`.

**Status:** project template only. Face Raiders has not been booted yet.

**No game files are included, and none may be added.** Bring your own dump from
your own console. Generated code and builds from it must not be shared either.
