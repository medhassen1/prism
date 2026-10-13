# Architecture

```
scene file --scene.cpp--> Scene --render.cpp--> Image --image.cpp/png.cpp--> .ppm / .png
                            |                    ^
                            |  camera.cpp        |  tone_map / gamma (color.h)
                            +--> HittableList --hit()--> HitRecord --Material::scatter()
```

## Layers

| layer       | files                                   | responsibility                              |
| ----------- | --------------------------------------- | ------------------------------------------- |
| math        | `vec3.h` `ray.h` `interval.h` `mat4.h` `rng.h` | value types, transforms, deterministic RNG |
| geometry    | `sphere.h` `plane.h` `triangle.h` `box.h` `disk.h` `cylinder.h` `instance.h` `hittable_list.h` | ray intersection |
| appearance  | `material.h/.cpp` `color.h`             | scattering, emission, tone mapping          |
| imaging     | `camera.h/.cpp` `image.h/.cpp` `png.cpp` `ascii.cpp` | rays out, pixels in, files out, `Image::stats` |
| scene       | `scene.h/.cpp`                          | text format parser building a `Scene`       |
| rendering   | `render.h/.cpp`                         | Monte Carlo loop and background lookup      |
| front end   | `cli.h/.cpp` `main.cpp`                 | arguments, progress, exit codes             |

Lower layers never include higher ones. Everything except `main.cpp` is
compiled into the `prism_lib` static library, which both the executable and
the tests link.

## Intersection contract

`Hittable::hit(ray, interval, record)` returns true only for a hit whose `t`
lies strictly inside the interval, and fills the record. Callers shrink the
interval to the closest hit found so far, so shapes never need to know about
each other. The record's normal always opposes the incoming ray;
`front_face` says whether the ray hit the outside.

`Instance` transforms the ray into object space, intersects, and maps the
result back. The direction is not renormalised, so `t` means the same in both
spaces. Normals use the inverse transpose.

## Light transport

`ray_color` is a recursive path tracer with one scattered ray per bounce.
Surfaces add their emission, then multiply the colour returned by the
scattered ray by the material's attenuation. Rays that miss everything read the
scene background. Recursion stops at `max_depth`, returning black.

## Determinism

All randomness flows from one `Rng` (xoshiro256**) seeded by `--seed`. Given
the same scene, size, samples, depth and seed the output is bit-identical,
which the golden-image test relies on. The golden hash was checked in Debug
and Release builds; it may change if a different libm or compiler flags alter
floating point rounding.

## Testing

`tests/harness.h` is a 60-line framework (`TEST`, `CHECK`, `CHECK_NEAR`).
`prism_tests [filter]` runs everything or only tests whose name contains the
filter. Run `cmake -DPRISM_SANITIZE=ON` to build the suite under ASan and UBSan.

## Exit codes

| code | meaning |
| ---- | ------- |
| 0 | success |
| 2 | command line usage error |
| 3 | scene file syntax error |
| 66 | scene file cannot be opened |
| 73 | output file cannot be written |
