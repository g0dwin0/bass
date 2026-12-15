# Bass

Bass is a Game Boy Advance emulator written in C++23. It interprets ARM and THUMB instructions, tracks memory access timing, and renders backgrounds and sprites into a 240 × 160 framebuffer. The SDL3 frontend includes Dear ImGui views for inspecting CPU registers, memory, interrupts and graphics.

| Backgrounds and sprites | Tile graphics |
|:---:|:---:|
| ![A character in a forest clearing in Pokémon Emerald](assets/pkmnem.png) | ![Kirby in Vegetable Valley](assets/kirb.png) |

These screenshots are from earlier builds. The numbers in the window titles are not benchmark results.

[CPU benchmark](docs/performance.md)

## Build and run

Use CMake 3.28 or newer, Ninja, a C++23 compiler and the SDL3 platform dependencies. CMake downloads pinned versions of SDL3, Dear ImGui and spdlog. The [Linux build workflow](.github/workflows/build.yml) lists the Ubuntu packages.

Run these commands from the repository root. Supply your own GBA BIOS at `roms/magic.bin` and pass the ROM path with `--file`.

```sh
cmake --preset release
cmake --build --preset release
./build/release/bass --file "/path/to/demo.gba"
```

**Known build issue on GCC 13** — the cycle counter in the debugger uses a format specifier that GCC rejects with warnings treated as errors. To try the frontend locally on Linux, configure a separate build directory that keeps this warning visible.

```sh
cmake --preset release -B build/local -DCMAKE_CXX_FLAGS=-Wno-error=format
cmake --build build/local --target bass
./build/local/bass -f "/path/to/demo.gba"
```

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

The [CPU reference run](docs/accuracy.md) matched 2,089,999 of 2,250,000 cases. To run just the timer checks, use `ctest --preset tests -R hardware.timer`.

## Limitations

- Audio output is disabled. Alpha blending, mosaic and some display modes are unfinished.
- The frontend shares emulator state across threads. Input, debugging and rendering can race with emulation.
- **Back up saves before running Bass.** EEPROM saves can be overwritten on exit without having been restored at startup. Saves are relative to the working directory under `saves/`.

## References

[GBATEK](https://problemkaputt.de/gbatek.htm) by Martin Korth and [Tonc](https://www.coranac.com/tonc/text/toc.htm) by Jasper Vijn informed the hardware implementation. CPU testing uses [SingleStepTests/ARM7TDMI](https://github.com/SingleStepTests/ARM7TDMI).

## License

Bass is licensed under the [MIT license](LICENSE). do whatever you want with it, just keep the copyright and license notice. a shout-out would be nice, but you don't have to :-)

Third-party code retains its own licenses.
