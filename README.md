# Metroid II room editor

Open `met2edit.bpr` to explore the Windows project from
`borland/cbuilder3/projects/met2edit`. The prototype displays rooms
using Game Boy tiles. The arrow keys select a room on a 16×16 map.
The loader expects a 262,144-byte file. Save recalculates the global
checksum and asks for an output path. Work on a copy.

Game files and extracted tile graphics are omitted. This is a separate
project from the [NES Metroid editor](https://github.com/khansen/metroid-editor).

The [original import](https://github.com/khansen/met2edit/tree/3d55b01cd63fd59ab1926f4828958339f45308b5)
keeps the project, sources, binary forms and resource file byte for byte.
The Windows project uses Borland C++Builder 3 and the VCL. Adjust the
local toolchain paths in the project file before building. Compiled
programs, routine IDE backups and external libraries are omitted.

## Portable tests

Use Make, Python 3 and a C++17 compiler on macOS or Linux.

```sh
make test
make sanitize
```

The tests check the project dependencies, binary form headers and event
handlers. They compile selected methods from the project sources with
test substitutes for platform APIs. The sanitizer build runs the same
tests with AddressSanitizer and UndefinedBehaviorSanitizer.

The tests feed synthetic bytes to the image class and check map pointers,
macro expansion, rendered pixels, navigation, incomplete reads and the
saved checksum. Files and graphics are simulated in memory. The tests
do not open Windows dialogs or require any game data.
