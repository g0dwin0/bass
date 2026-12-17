# Bass

Bass is a Game Boy Advance emulator written in C++23. It interprets ARM and THUMB instructions, tracks memory access timing, and renders backgrounds and sprites into a 240 × 160 framebuffer. The SDL3 frontend includes Dear ImGui views for inspecting CPU registers, memory, interrupts and graphics.

| Backgrounds and sprites | Tile graphics |
|:---:|:---:|
| ![A character in a forest clearing in Pokémon Emerald](assets/pkmnem.png) | ![Kirby in Vegetable Valley](assets/kirb.png) |

These screenshots are from earlier builds. The numbers in the window titles are not benchmark results.

[CPU benchmark](docs/performance.md)

## Downloads

The [nightly prerelease](https://github.com/g0dwin0/bass/releases/tag/nightly) updates after each push to `master` that passes both builds and their tests.

- [Windows x64](https://github.com/g0dwin0/bass/releases/download/nightly/bass-windows-x64.zip)
- [Linux x64](https://github.com/g0dwin0/bass/releases/download/nightly/bass-linux-x64.tar.gz) (built on Ubuntu 24.04)

## Windows x64

Extract the Windows archive and open PowerShell in that directory. Supply your own BIOS and ROM.

```powershell
.\bass.exe --bios "C:\GBA\bios.bin" --file "C:\GBA\demo.gba"
```

The Windows build links SDL3 and the MinGW runtimes statically. Save files go in `saves` under the current working directory.

To build from source, open the [MSYS2](https://www.msys2.org/) **UCRT64** terminal and run these commands from the repository root.

```sh
pacman -S --needed mingw-w64-ucrt-x86_64-{gcc,cmake,ninja}
cmake --preset release
cmake --build --preset release
./build/release/bass.exe --help
```

## Linux build

Use CMake 3.28 or newer, Ninja, a C++23 compiler and the SDL3 platform dependencies. CMake downloads pinned versions of SDL3, Dear ImGui and spdlog. The [Linux build workflow](.github/workflows/build.yml) lists the Ubuntu packages.

Run these commands from the repository root. Supply your own GBA BIOS at `roms/magic.bin` or specify its location with `--bios` and pass the ROM path with `--file`.

```sh
cmake --preset release
cmake --build --preset release
./build/release/bass --file "/path/to/demo.gba"
```

The main thread polls input, runs the emulator until VBlank, then renders the completed frame and debugger views.

## Controls

| GBA | Keyboard |
|---|---|
| D-pad | Arrow keys |
| A / B | Z / X |
| L / R | A / S |
| Start / Select | Enter / Backspace |

Set `SPDLOG_LEVEL=debug` for additional diagnostics or `SPDLOG_LEVEL=EEPROM=trace` to trace EEPROM commands.

## Tests

The core tests run without a BIOS or game ROM. The [test setup](tests/readme.md) explains how to obtain the upstream ARM7TDMI vectors.

```sh
cmake --preset release
cmake --build --preset tests
ctest --preset tests
```

The [CPU reference run](docs/accuracy.md) matched 2,089,999 of 2,250,000 cases. To run the BIOS-free timer, frame and save checks without the external vectors, use `ctest --preset tests -R "^(hardware|core)\."`.

## Limitations

- Audio output is disabled. Alpha blending, mosaic and some display modes are unfinished.
- Saves use `saves/<game code>.sav` in the working directory. EEPROM support is limited to 8 KiB saves. Keep backups when trying a new ROM.

## References

[GBATEK](https://problemkaputt.de/gbatek.htm) by Martin Korth and [Tonc](https://www.coranac.com/tonc/text/toc.htm) by Jasper Vijn informed the hardware implementation. CPU testing uses [SingleStepTests/ARM7TDMI](https://github.com/SingleStepTests/ARM7TDMI).

## License

Bass is licensed under the [MIT license](LICENSE). do whatever you want with it, just keep the copyright and license notice. a shout-out would be nice, but you don't have to :-)

Third-party code retains its own licenses.
