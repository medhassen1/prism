# Style

- C++17, no exceptions across module boundaries except in the scene parser.
- 4-space indent, 100 column limit, braces on the same line.
- Headers use `#pragma once`; types are `PascalCase`, functions and
  variables `snake_case`, constants `kPascalCase`.
- Prefer `struct` for plain data; keep headers small and self-contained.
- Everything lives in `namespace prism`.
