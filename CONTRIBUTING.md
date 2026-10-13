# Contributing

## Build and test

```bash
make test        # release build plus the unit tests
make sanitize    # the same tests under ASan and UBSan, warnings as errors
make gallery     # render every bundled scene to build/gallery
```

## Guidelines

- Every shape, material and scene command needs unit tests next to the
  existing ones in `tests/`.
- A change to rendering behaviour will move the golden image hash in
  `tests/test_render.cpp`. Confirm the picture still looks right, then update
  the hash in the same commit and say why in the message.
- Keep headers dependency-light. Follow `STYLE.md`; `.clang-format` encodes it.
- New scene commands must be documented in `docs/SCENE_FORMAT.md`.
- Keep commits small: one logical change, imperative subject line.
