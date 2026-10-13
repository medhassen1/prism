# Prism

A dependency-free C++17 ray tracer. Prism renders scenes made of spheres,
planes, boxes, cylinders, disks and triangles with diffuse, metal, glass and
emissive materials, a thin-lens camera with depth of field, and writes PPM or
PNG images. Scenes are plain text files. Everything, including the PNG
encoder and the test framework, is in this repository: only a C++17 compiler
and CMake are needed.

| ![spheres](docs/images/spheres.png) | ![gallery](docs/images/gallery.png) |
| ----------------------------------- | ----------------------------------- |
| ![cornell](docs/images/cornell.png) | ![dof](docs/images/dof.png)         |

## Build and run

```bash
make                 # configure and build into build/
make test            # run the unit tests
make sanitize        # tests under AddressSanitizer and UBSan
./build/prism scenes/spheres.scene -o out.png -w 400 -s 100
```

Options:

```
-o, --output FILE   .ppm or .png (default out.ppm)
-w, --width N       image width (default 400, or the scene's `image` line)
-H, --height N      image height (default: from the aspect ratio)
-s, --samples N     samples per pixel (default 50)
-d, --depth N       maximum bounces (default 20)
    --seed N        random seed; output is bit-identical for the same seed
    --tonemap M     none | reinhard | aces
    --ascii         also print a terminal preview
-q, --quiet         no progress output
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
scenes: `spheres`, `gallery`, `cornell`, `dof`, `triangles`, `lights`, `meshes`,
`models` and `bvh_stress`.

![procedural meshes](docs/images/meshes.png)
![OBJ models](docs/images/models.png)

## Features

- Shapes: sphere, plane, triangle, quad, box, disk, ring, cylinder; any shape
  can be rotated, scaled and translated with scene modifiers.
- Materials: Lambertian, metal with fuzz, dielectric with Schlick Fresnel
  and total internal reflection, emissive.
- Triangle meshes with smooth shading, an OBJ loader (quads and polygons,
  negative indices, groups) and generators for icospheres, tori and wavy grids.
- SAH bounding volume hierarchy at the scene level and inside every mesh:
  about 100x faster than brute force on a 100k triangle scene, with identical
  images ([benchmarks](docs/BENCHMARKS.md)).
- Thin-lens camera with field of view, aperture and focus distance.
- Tone mapping (Reinhard, ACES) and gamma encoding.
- Deterministic xoshiro256** RNG, so renders and tests are reproducible.
- PNG writer using stored deflate blocks; no zlib needed.
- 170 unit and integration tests, including golden-image checksums and
  BVH-versus-brute-force equivalence, clean under ASan and UBSan.

## Layout

```
src/        renderer library plus main.cpp
tests/      test harness and test_*.cpp
scenes/     example scenes; scenes/models holds generated OBJ files
docs/       scene format, architecture, benchmarks, roadmap, showcase images
scripts/    render_all.sh, bench_bvh.sh, gen_models.py
```

See [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) for how the pieces fit and
[docs/ROADMAP.md](docs/ROADMAP.md) for what comes next (textures, lights,
multithreading).

## License

MIT, see [LICENSE](LICENSE).
