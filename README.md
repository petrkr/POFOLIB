# POFOLIB - Portfolio Libraries

C library (bcc/dev86) for the Atari Portfolio: ROM services (INT 60h/61h),
graphics, events, smart cable and a tiny libc replacement. Only used
functions are linked (`pofo.mk` builds a per-project `libpofo.a`).

## Docs

- [docs/API.md](docs/API.md): modules, conventions, errors
- [docs/GFX.md](docs/GFX.md), [docs/EVENT.md](docs/EVENT.md)
- [docs/INT60H.md](docs/INT60H.md), [docs/INT61H.md](docs/INT61H.md): ROM calls and quirks
- [docs/DOS.md](docs/DOS.md): ROM DOS read-past-EOF quirk
- [docs/TESTING.md](docs/TESTING.md), [examples/](examples/README.md), [CHANGELOG.md](CHANGELOG.md)

## Versioning

Semantic versioning; single source of truth is `include/pofo.h`:

```c
#define POFO_VERSION_MAJOR 1
#define POFO_VERSION_MINOR 0
#define POFO_VERSION_PATCH 0
#define POFO_VERSION ...            /* 0xMMmmpp, composed from the three */
```

```c
#if POFO_VERSION < 0x010000L
#error POFOLIB 1.0.0 or newer required
#endif
```

At run time: `tiny_fmt(buf, "%u.%u.%u", POFO_VERSION_MAJOR, POFO_VERSION_MINOR,
POFO_VERSION_PATCH)`. In make, after `include pofo.mk`, `$(POFO_VERSION)` is
`"M.m.p"`.

Release: bump the three macros, add a `CHANGELOG.md` section, tag `vM.m.p`.
