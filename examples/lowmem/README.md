# lowmem

Same kind of program as the other examples, started by its own
`start.c` instead of the libdos startup. Built with `-C-c -C-f` and
linked with `-x`. Run-tested in MAME (pofo driver).

## What start.c does

- `_start` is the entry point. A `.COM` is entered at offset 0x100 and
  `start.c` is the first object on the link line, so `_start` is the
  first byte of the text segment. ld86 follows references from `_start`
  (or `_main` when there is none) and silently drops everything
  unreachable, so the symbol must exist and `start.c` must come first.
- Segment/stack setup: the data segment is placed `__segoff` paragraphs
  after CS (right behind the text). DS = ES = SS are set to it, SP to
  the top of that segment, capped at 64K or at the memory DOS gave the
  program (word at PSP:2).
- BSS (`__edata`..`__end`) is zeroed with `rep stosb`.
- `call _main`, then exit with `INT 21h`, `AX=4C00h` (exit code 0, the
  return value of `main` is ignored).

## Why skip the libdos crt0

The libdos startup pulls in its exit handlers, `errno`, the heap
(`brk`) module and the argv/environment parsing. For a program that only
uses `tiny_*` and `pofo_*` none of that is needed. Also, libdos is built
for the default stack convention, so with `-C-f` its argument-taking
functions cannot be called anyway.

## Constraints

- Compile everything with the same `-C-c -C-f` (pofo_lib derives
  `__CALLER_SAVES__`/`__FIRST_ARG_IN_AX__` for the library; use
  `pofo_cflags` for your own sources with `#asm`).
- No libc function that takes arguments (`printf`, `strlen`, `read`,
  ...): libdos expects arguments on the stack. Use `tiny_*`.
- No stdio, no `malloc`/`brk`/heap, no `atexit`/`exit()` cleanup
  (`exit()` from libc is not linked either; return from `main` or issue
  `INT 21h` yourself).
- BSS is zeroed by `start.c` (as in libdos). Initialised data is part of
  the .COM image.
- argc/argv and the environment are not set up and `main()` takes no
  parameters. The PSP is still at CS:0000 (CS is unchanged in a .COM),
  so the command tail (length byte at CS:0080h, then the text) can be
  read from `#asm` code via a CS override; DS/ES no longer point at it.
- Stack is the rest of the 64K segment (up to the memory top); no
  overflow check.

## Size

Measured with the earlier, smaller `lowmem.c` (current one: 1044 B, it also prints SP/DS/CS). Same source, same library (`-O -C-c -C-f`, modules screen+tiny):

| startup                        | .COM bytes |
|--------------------------------|-----------:|
| `start.c`, `-x` (this example) | 792        |
| libdos crt0 (default link)     | 940        |
