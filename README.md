# POFOLIB - Portfolio Libraries

## Versioning

Semantic versioning (`MAJOR.MINOR.PATCH`). The single source of truth is
`include/pofo.h`:

```c
#define POFO_VERSION_MAJOR 0
#define POFO_VERSION_MINOR 0
#define POFO_VERSION_PATCH 1
#define POFO_VERSION 0x000001L      /* 0xMMmmpp */
```

The macros cost nothing in the binary.

Require a minimum version at compile time:

```c
#include "pofo.h"
#if POFO_VERSION < 0x000001L
#error POFOLIB 0.0.1 or newer required
#endif
```

Print it at run time (links `tiny_fmt` only if you do this):

```c
tiny_fmt(buf, "POFOLIB %u.%u.%u", POFO_VERSION_MAJOR,
         POFO_VERSION_MINOR, POFO_VERSION_PATCH);
```

In make, after `include pofo.mk`, `$(POFO_VERSION)` holds `"M.m.p"`
(parsed from `pofo.h`), e.g. for a build id or package name.

Release: bump the four macros in `include/pofo.h`, add a section to
`CHANGELOG.md`, tag the commit `vM.m.p`.

## Modules

`screen box dialog menu edit gfx pff event rom sound disk serial` wrap ROM
services (`pofo_<module>_*`); `tiny` and `smartcable` are standalone. The
`smartcable_*` and `tiny_*` functions deliberately have no `pofo_` prefix:
object names must stay unique within 14 characters (the `ar` member name
limit), which `pofo_smartcable_*` / `pofo_tiny_str_*` would break.
