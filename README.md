# Prism

A dependency-free C++17 ray tracer. Prism renders scenes made of spheres,
planes, boxes, cylinders, disks, triangle meshes and OBJ models with diffuse,
metal, glass and emissive materials, textures, point, spot and area lights, and
a thin-lens camera. It is multithreaded, renders progressively, can denoise,
and writes PPM or PNG. Scenes are plain text files. Everything, including the
PNG encoder, the denoiser and the test framework, is in this repository: only a
C++17 compiler and CMake are needed.

| ![spheres](docs/images/spheres.png) | ![gallery](docs/images/gallery.png) |
| ----------------------------------- | ----------------------------------- |
| ![cornell](docs/images/cornell.png) | ![dof](docs/images/dof.png)         |

## Build and run

```bash
make                 # configure and build into build/
make test            # run the unit tests
make sanitize        # tests under AddressSanitizer and UBSan
make tsan            # tests under ThreadSanitizer
./build/prism scenes/spheres.scene -o out.png -w 400 -s 100 -j 0
```

Options (`prism --help` lists them all):

```
-o, --output FILE      .ppm or .png (default out.ppm)
-w, --width N          image width (default 400, or the scene's `image` line)
-H, --height N         image height (default: from the aspect ratio)
-s, --samples N        samples per pixel (default 50)
-d, --depth N          maximum bounces (default 20)
    --seed N           random seed; same seed, same image
-j, --threads N        worker threads; 0 uses every core (default 1)
    --tile N           tile edge in pixels (default 16)
    --pass-samples N   samples per progressive pass
    --time SEC         stop after the first pass that ends past SEC seconds
    --snapshot SEC     rewrite the output every SEC seconds while rendering
    --denoise          filter noise using albedo, normal and depth buffers
    --tonemap M        none | reinhard | aces | filmic
    --exposure EV      exposure compensation in stops
    --bloom S          glow around bright areas
    --reference F      report PSNR against a reference PPM
    --no-bvh           disable acceleration structures (for comparison)
    --stats            print scene and BVH statistics
    --ascii            also print a terminal preview
-q, --quiet            no progress output
```

## A scene in ten lines

```
camera from 0 1.2 4  at 0 0.4 0  fov 40
material ground lambertian 0.5 0.55 0.45
material mirror metal 0.85 0.85 0.9 0.0
material glass  dielectric 1.5
plane  0 0 0  0 1 0  ground
sphere -1.2 0.5 0  0.5  mirror
sphere  1.2 0.5 0  0.5  glass
```

The full language is in [docs/SCENE_FORMAT.md](docs/SCENE_FORMAT.md). Bundled
scenes: `spheres`, `gallery`, `cornell`, `dof`, `triangles`, `lights`,
`lighting`, `textures`, `meshes`, `models` and `bvh_stress`.

| ![lighting](docs/images/lighting.png) | ![textures](docs/images/textures.png) |
| ------------------------------------- | ------------------------------------- |
| ![lights](docs/images/lights.png)     | ![meshes](docs/images/meshes.png)     |

## Features

- **Geometry:** sphere, plane, triangle, quad, box, disk, ring, cylinder; any
  shape can be rotated, scaled and translated. Indexed triangle meshes with
  smooth shading, an OBJ loader (quads, polygons, negative indices, groups) and
  generators for icospheres, tori and wavy grids.
- **Acceleration:** SAH bounding volume hierarchies at the scene level and
  inside every mesh; 25x to 80x faster than brute force on the mesh scenes with
  identical images ([benchmarks](docs/BENCHMARKS.md)).
- **Materials and textures:** Lambertian, metal with fuzz, dielectric with
  Schlick Fresnel, emissive; solid, checker, UV checker, noise, marble and image
  textures.
- **Lighting:** an iterative path tracer with Russian roulette and explicit
  light sampling for point, spot and area lights, plus sky or gradient
  backgrounds.
- **Camera:** field of view, aperture and focus distance for depth of field.
- **Performance:** tile-based multithreading whose output does not depend on the
  thread count; about 5x speedup on 10 threads on this machine.
- **Progressive rendering:** multi-pass renders, periodic snapshots and time
  budgets.
- **Denoising:** edge-avoiding a-trous filter guided by albedo, normal and depth,
  with PSNR reporting against a reference; up to 11 dB gain at low sample counts.
- **Post effects:** exposure, bloom, and Reinhard, ACES or filmic tone mapping.
- **Output:** PPM and a hand-written PNG encoder (stored deflate, no zlib).
- **Quality:** 260+ unit and integration tests, golden-image checksums,
  BVH-versus-brute-force and thread-count equivalence checks, clean under ASan,
  UBSan and TSan.

| noisy, 16 spp                                    | denoised, 16 spp                                 |
| ------------------------------------------------ | ------------------------------------------------ |
| ![noisy](docs/images/cornell_noisy.png)          | ![denoised](docs/images/cornell_denoised.png)    |

```bash
build/prism scenes/cornell.scene -w 300 -s 16 -j 0 --denoise -o denoised.png
build/prism scenes/cornell.scene -w 600 -s 4000 -j 0 -o reference.ppm   # converged reference
build/prism scenes/cornell.scene -w 600 -s 16 -j 0 --denoise --reference reference.ppm -o out.png
```

## Layout

```
src/        renderer library plus main.cpp
tests/      test harness and test_*.cpp
scenes/     example scenes; scenes/models holds generated OBJ files
docs/       scene format, architecture, benchmarks, roadmap, showcase images
scripts/    render_all.sh, bench_*.sh, denoise_eval.sh, gen_models.py, make_brick.py
```

See [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) for how the pieces fit,
[docs/BENCHMARKS.md](docs/BENCHMARKS.md) for measurements and
[docs/ROADMAP.md](docs/ROADMAP.md) for the plan.

## License

MIT, see [LICENSE](LICENSE).
