# how accurate is bass?

i ran all 45 files from [singlesteptests/arm7tdmi](https://github.com/SingleStepTests/ARM7TDMI/tree/e3097d88d428752736b949d94c094d5da50f0db6/v1). 50,000 tests per file, 2,250,000 in total.

| mode | passed | total | % |
|---|---:|---:|---:|
| arm | 878,403 | 1,000,000 | 87.84% |
| thumb | 1,211,596 | 1,250,000 | 96.93% |
| both | 2,089,999 | 2,250,000 | 92.89% |

does this mean 92.89% of gba games work? nope. each test runs a single instruction and checks what happened to the registers, the pipeline and the reads/writes on the bus. it doesn't check cycle timing.

## what failed?

160,001 tests. a few things i noticed while going through the results.

- the first arm mul/mla mismatch is in the cpsr. i haven't excluded the flags for mul or mull.
- arm cdp is in there as well. bass doesn't implement it. the first mismatch is a missing bus access.
- the first thumb bl suffix mismatch is r15. the runner compares the entire value, incl. the low bits.

i've left all of these in the results. some of this could be down to how the test runner handles a case, so i'd like to look into those before blaming the cpu.

[here's how to run the tests](../tests/readme.md). ctest will report a failure if even one case fails.

## what about the games?

the screenshots in the readme are from older builds. i haven't checked how far you can get in each game on this revision.

- display modes 0, 1, 3 & 4 have rendering code. modes 2 & 5, alpha blending and mosaic still need work.
- immediate, hblank and vblank dma are implemented. special dma isn't.
- the timer tests cover the start delay, disabled timers and reloading on overflow.
- audio is disabled.
- back up your saves! eeprom saves aren't loaded yet and bass can overwrite them on exit.
