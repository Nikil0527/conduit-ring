# Decisions

## 2026-12-04 TSan needs ASLR off on newer kernels

TSan crashes at startup with "unexpected memory mapping" on the WSL2 6.6 kernel, the kernel randomizes addresses more than TSan's layout expects

Workaround is running the tsan build and tests under `setarch $(uname -m) -R`, CI does the same. Lowering `vm.mmap_rnd_bits` to 28 also works but needs sudo, see `scripts/tune_machine.sh`

## 2026-12-04 Stress test defaults to 1e7 messages

1e9 per capacity is too slow for every ctest run, especially under TSan. Default is 1e7, set `CONDUIT_STRESS_N=1000000000` for a long local run

## 2026-12-05 RapidCheck pinned to a commit

RapidCheck has no release tags so it's pinned to a commit hash instead of a version
