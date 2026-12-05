# Log

## 2026-12-04

- cmake setup with debug, release, relwithdebinfo, asan and tsan presets
- mutex queue baseline
- naive spsc ring with unit tests and a two thread stress test
- stress test clean under tsan, everything passes on gcc and clang

## 2026-12-05

- rapidcheck property test for the naive ring against a deque, 10000 cases
- rust workspace with the loom shim and cache line padding
- ci for c++ (gcc and clang, asan, tsan), rust and formatting
- machine report and tuning scripts
