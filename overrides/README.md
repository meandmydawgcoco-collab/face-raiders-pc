# overrides/

Hand-written C replacements for individual functions in Face Raiders. 3dsrecomp
puts these in place of its own translation when you build with:

```
3dsrecomp build dumps\faceraiders.cia --overrides overrides
```

## Format (from fearkov/3dsrecomp `docs/overrides.md`)

```c
#include "overrides.h"

RECOMP_OVERRIDE(0x0012A4F0) {          /* address of the game function */
    /* arguments arrive in ctx->r[0..3], the result goes in ctx->r[0] */
    ctx->r[0] = 0;
    RETURN_TO(ctx->r[14]);              /* return to the caller */
}
```

- The address is the function's address in the game's code. An **odd** address
  means a Thumb function (e.g. `0x0012A4F1`).
- Helpers: `mem_read8`, `mem_read32`, `mem_write32`, `CALL`, `TAIL_CALL`,
  `RETURN_TO`, and `RECOMP_ORIGINAL(addr)` (call the original version).
- Read the real `docs/overrides.md` and `abi/recomp.h` in fearkov/3dsrecomp
  before writing one. The details may have changed.

## Files

- `widescreen.c.example`: the plan for the 16:9 projection fix (GUIDE.md Phase 8,
  Option C). It's an `.example` because we don't know the real address yet.
  Rename it to `widescreen.c` once the address is found.

Overrides contain **our** code only, so they are safe to commit. Don't paste
large chunks of generated game code in here.
