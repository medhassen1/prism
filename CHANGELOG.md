# Changelog

## [0.1.0] - 2026-10-20

First release.

### Rendering
- Iterative path tracer with Russian roulette and explicit light sampling for point, spot and area lights (shadow rays); sky, colour and gradient backgrounds.
- Materials: Lambertian, metal with fuzz, dielectric with Schlick Fresnel and total internal reflection, emissive.
- Textures: solid, 3D checker, UV checker, Perlin noise (smooth, turbulence, marble) and PPM images, via a `texture` scene command.
- Shapes: sphere, plane, triangle, quad, box, disk, ring, cylinder, with instance transforms (rotate, scale, translate).
- Triangle meshes with smooth shading and UV interpolation, an OBJ loader (`v`/`vt`/`vn`/`f`, negative indices, polygon fans, groups, line-numbered errors), and icosphere, torus and grid generators.
- Thin-lens camera with field of view, aperture and focus distance.

### Performance
- SAH bounding volume hierarchy at the scene level and inside every mesh, with iterative traversal; 25x to 81x faster than brute force on the mesh scenes with identical images. `--stats` and `--no-bvh`.
- Tile-based multithreading (`-j`, `--tile`) with per-tile random streams: output is bit-identical for any thread count.
- Progressive rendering: multi-pass (`--pass-samples`), periodic snapshots (`--snapshot`) and time budgets (`--time`).

### Image quality
- Edge-avoiding a-trous denoiser guided by albedo, normal and depth buffers (`--denoise`, `--denoise-strength`); MSE, PSNR and mean absolute error metrics and `--reference` reporting.
- Exposure, Gaussian bloom, and Reinhard, ACES and Hable filmic tone mapping.
- PPM and PNG writers (stored deflate, no zlib); ASCII preview and image statistics.

### Tooling
- Text scene format with line-numbered errors; `prism` CLI; eleven example scenes and generated OBJ models.
- Dependency-free test harness: 262 tests including golden-image checksums, BVH-versus-brute-force and thread-count equivalence; clean under ASan, UBSan and TSan.
- Scripts: `render_all.sh`, `bench_bvh.sh`, `bench_throughput.sh`, `bench_threads.sh`, `denoise_eval.sh`, `gen_models.py`, `make_brick.py`.
- CI on GCC and Clang (Linux) and Clang (macOS) with `-Werror`, sanitizer and ThreadSanitizer jobs, a benchmark smoke test and a gallery render; a release workflow that packages archives on `v*` tags.
- Documentation: scene format, architecture, benchmarks (measured on one machine), roadmap, contributing guide, style notes.

### Known limitations
- No importance sampling of emissive meshes: only point, spot and area lights are sampled explicitly, so tiny bright emitters elsewhere converge slowly.
- The denoiser slightly blurs already-clean renders (see the benchmark table); it is meant for low sample counts.
- The golden-image hashes depend on floating-point rounding and may need regenerating on other compilers or libms (see CONTRIBUTING.md).
- The Clang and macOS CI jobs have not been run yet; local verification was GCC on Linux only.
