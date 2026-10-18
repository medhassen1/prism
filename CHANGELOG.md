# Changelog

## [Unreleased]

### Added
- Textures: solid, 3D checker, UV checker, Perlin noise (smooth, turbulence, marble) and PPM images; `texture` scene command and textured materials.
- Point, spot and area lights with next-event estimation and shadow rays; `light` scene command.
- Iterative path tracer with Russian roulette; golden hashes regenerated for the new sampling sequence.
- Scenes `textures` and `lighting`; `scripts/make_brick.py`.
- BVH with a binned surface area heuristic, iterative traversal and `--stats`; `--no-bvh` for comparison.
- `bounding_box` on every shape, instance and list.
- Triangle meshes with smooth shading and UV interpolation, each with its own BVH.
- OBJ loader: `v`/`vt`/`vn`/`f`, negative indices, polygon fans, groups, line-numbered errors.
- Mesh generators (icosphere, torus, grid) and scene commands `mesh`, `icosphere`, `torus`, `grid`.
- Scenes `meshes`, `models` and `bvh_stress`; generated OBJ models; `scripts/bench_bvh.sh`.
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
