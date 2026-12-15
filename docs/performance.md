# how fast is the interpreter?

i wanted to see how fast bass could execute a single instruction over and over again. so i picked one that’s pretty easy to check, add 1 to r0 :-)

```sh
cmake --preset release
cmake --build build/release --target bass-bench
./build/release/bass-bench
```

the [benchmark](../benchmarks/dispatch.cpp) calls `ARM7TDMI::execute` directly. it runs `adds r0, r0, #1` in arm mode (`0xe2900001`) and `adds r0, #1` in thumb mode (`0x3001`). both update the flags.

r0 starts at 0 and should be 5,000,000 by the end of each run. if it isn't, the benchmark fails. there's one warm-up run per mode, then 9 timed runs.

## results

ryzen 7 5800x, ubuntu 24.04, gcc 13.3, release build (`-O3`), single thread. numbers are in millions of instructions per second.

| mode | median | min | max |
|---|---:|---:|---:|
| arm | 57.23 | 52.55 | 68.71 |
| thumb | 115.60 | 101.18 | 130.53 |

how many fps does that translate to? no idea. there's no instruction fetch, memory access, dma or rendering here. i use this to compare changes to the interpreter on the same machine.
