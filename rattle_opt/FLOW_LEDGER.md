# Flow Ledger — `akb825/Cuttlefish`

## Session Log
- Cloned `akb825/Cuttlefish` (`master` @ `5fe6c36`) into `/home/offlineartisan/code/rattle-scratchpad/Cuttlefish`.
- Verified Apache-2.0 root + per-file headers, no AI bans, no CLA/DCO, 0 open PRs.
- Initialized `lib/FreeImage` and `lib/glm` submodules; built unmodified Release baseline (`build-base/output/libcuttlefish.a`, 554/554 targets, GCC 16.2.1, `-O3 -DNDEBUG -Wall -Werror -Wconversion -Wno-sign-conversion -fno-strict-aliasing`).
- Reused `@rattle_dsp_proofs//dsp_core` (`GridIndex`, `BitPack`, `Lanes`, `Canon`, `SimdLanes`) in `rattle_opt/` (`#![targets("x86_64-linux")]`, `#![total]`, `proved = True`, 0 axioms, 0 `unsafe` blocks).
- Fixed `rattle_opt/opt/proofs/Invariants.antt` outer-loop invariant guards (`(0 < now.remaining) → ...`) so `rows-preserved` proves when the final batch terminates mid-row.
- Added `rattle_opt/proofs/Lib.antt` for `//:cuttlefish_bridge`, plus unit tests in `base/src/lib.rt` and `opt/src/lib.rt`.
- Verified `bazel test --jobs=2 --nocache_test_results //base/... //opt/...`: 2/2 tests passed (`//base:cuttlefish_base_test`, `//opt:cuttlefish_opt_test`).
- Verified `bazel build --jobs=2 //:cuttlefish_bridge //:libcuttlefish_rattle.so`: succeeded cleanly.
- Verified `dup_scan.py --min 2 --extra rattle_opt`: 0 duplicates of `dsp_core`.
- **Rattle planted-bug check:** mutated `col = 0` -> `col = 1` in `opt/src/lib.rt`; `bazel build //opt:cuttlefish_opt` failed with 2 proof errors (`rows-preserved` in both `r5g6b5_batch_opt` and `rgba_unorm8_batch_opt`). Restored `col = 0`; build and tests passed.
- **Disassembly check (`objdump -d bazel-bin/libcuttlefish_rattle.so`):**
  - `cuttlefish_base::r5g6b5_batch_base`: 155 insns, `div=3`, `ud2=0`
  - `cuttlefish_opt::r5g6b5_batch_opt`: 144 insns, `div=2` (only initial `start/width` and `start%width`, 0 inside `'cols`), `ud2=0`
  - `cuttlefish_base::rgba_unorm8_batch_base`: 166 insns, `div=3`, `ud2=0`
  - `cuttlefish_opt::rgba_unorm8_batch_opt`: 139 insns, `div=2`, `ud2=0`
- **Direct FFI parity (`rattle_opt/harness/ffi_parity.cpp`, pinned CPU 0, `-ffp-contract=off`):**
  - `FFI_PARITY_OK sizes=12 total_pixels=18448 diffs=0` (against unmodified `libcuttlefish.a`!)
  - `RATTLE_BENCH 1024x1024 R5G6B5 base=14.8061ms opt=3.0791ms (4.81x)`
  - `RATTLE_BENCH 1024x1024 RGBA8  base=17.1016ms opt=3.7906ms (4.51x)`
  - `RATTLE_BENCH 1023x1025 R5G6B5 base=14.9878ms opt=3.0628ms (4.89x)`
  - `RATTLE_BENCH 1023x1025 RGBA8  base=17.3083ms opt=3.8207ms (4.53x)`
- **Golden verification (`verify_bench_base verify`):** 468/468 cases matched `rattle_opt/harness/golden_digests.txt` with 0 diffs.
- **Baseline `-fstack-usage` (`StandardConverter.cpp`):** 80 bytes per converter `process()` (96 bytes for `E5B9G9R9UFloatConverter`).

## Verification Checklist
- [x] Baseline `libcuttlefish.a` build + golden digests + pinned CPU-0 baseline benchmark
- [x] Rattle `//base:...` and `//opt:...` proved (`#![total]`, `proved = True`, 0 axioms, 0 `unsafe` blocks)
- [x] `dup_scan.py` reports 0 `dsp_core` duplicates
- [x] Rattle planted-bug check (fails on corrupted kernel, passes restored)
- [x] `libcuttlefish_rattle.so` built + `objdump -d` checked + FFI parity harness
- [ ] Clean native C++ backport on `perf/row-major-standard-converters`
- [ ] Parity + edge sizes + ASan/UBSan + `-fstack-usage` + native planted-bug checks
- [ ] Pinned CPU-0 (`taskset -c 0`) interleaved multi-arm benchmark (>=20 rounds)
- [ ] `untificate lint --as PR_BODY.md --json` -> `next_step == "stop"`
- [ ] `stage_and_post_pr.py --push-rattle-opt --open-upstream`
- [ ] Mandatory cleanup: `bazel clean --expunge && bazel shutdown` + remove native `build*` dirs
