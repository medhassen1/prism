# Contributing

## Build and test

```bash
make test        # release build plus the unit tests
make sanitize    # the same tests under ASan and UBSan, warnings as errors
make tsan        # the same tests under ThreadSanitizer
make gallery     # render every bundled scene to build/gallery
```

Measurements live in `docs/BENCHMARKS.md` and come from `scripts/bench_*.sh`
and `scripts/denoise_eval.sh`. If you change performance-sensitive code, rerun
the relevant script and update the table in the same commit, noting the
machine and that other load can move the numbers.

## Guidelines

- Every shape, material and scene command needs unit tests next to the
  existing ones in `tests/`.
- A change to rendering behaviour will move the golden image hash in
  `tests/test_render.cpp`. Confirm the picture still looks right, then update
  the hash in the same commit and say why in the message.
- Keep headers dependency-light. Follow `STYLE.md`; `.clang-format` encodes it.
- New scene commands must be documented in `docs/SCENE_FORMAT.md`.
- Output must stay independent of the thread count: anything random in a tile
  must come from that tile's own `Rng`. `scripts/bench_threads.sh` and the
  thread tests will catch a regression.
- Keep commits small: one logical change, imperative subject line.
