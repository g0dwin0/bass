# cpu and timer tests

the cpu runner uses the binary v1 vectors from [singlesteptests/arm7tdmi](https://github.com/singlesteptests/arm7tdmi/tree/e3097d88d428752736b949d94c094d5da50f0db6/v1).
the files are external and require about 891 mebibytes plus git history. from the project root, run

```sh
git clone https://github.com/singlesteptests/arm7tdmi.git build/arm7tdmi
(cd build/arm7tdmi && git checkout --detach e3097d88d428752736b949d94c094d5da50f0db6)
ln -s ../build/arm7tdmi/v1 tests/v1
cmake --preset release
cmake --build --preset tests
ctest --preset tests
```

if `tests/v1` already contains the `.json.bin` files, start with the cmake commands. no bios or json conversion is required.

the pinned suite contains 45 files of 50,000 cases each. the runner reads every
matching file and reports the first failing zero-based index per file. a missing
or empty directory, malformed input or any mismatch fails the run. to investigate
a subset, pass a directory containing those files to `build/release/bass-sst`.

each case executes one instruction with a replay bus. the runner checks general
and banked registers, cpsr, spsrs, the two pipeline entries, and ordered bus
accesses (direction, width, aligned address and write data). it compares r15
and multiply flags exactly. it does not check cycle timing, access flags or
distinguish instruction reads from data reads. a mismatch needs investigation
before attributing it to the cpu, the replay bus or the reference vectors.

run just the timer checks with `ctest --preset tests --tests-regex hardware.timer`.
