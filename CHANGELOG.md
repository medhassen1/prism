# Changelog

## [Unreleased]

### Added
- Project scaffold with CMake, Makefile, style notes, CI (build, sanitizers, gallery render).
- Math: `Vec3`, `Ray`, `Interval`, `Mat4` with inverse, xoshiro256** `Rng`.
- Shapes: sphere, plane, triangle, box, disk, ring, cylinder, quad, plus `Instance` transforms.
- Materials: Lambertian, metal, dielectric (Schlick), emissive.
- Thin-lens `Camera`, tone mapping (Reinhard, ACES), gamma encoding.
- PPM and PNG (stored deflate) writers; ASCII preview; image statistics.
- Text scene format with line-numbered errors; `prism` CLI with seeds, tone maps and progress.
- Six example scenes and four showcase renders.
- Dependency-free test harness with 100 tests, including a golden-image checksum.
- Sanitizer (`PRISM_SANITIZE`) and `-Werror` (`PRISM_WERROR`) build options.
