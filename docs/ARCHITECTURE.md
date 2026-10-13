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
| acceleration | `aabb.h` `bvh.h/.cpp`                  | bounding boxes, SAH bounding volume hierarchy |
| meshes      | `mesh_data.h/.cpp` `mesh.h/.cpp` `mesh_gen.h/.cpp` `obj.h/.cpp` | indexed triangles, OBJ loading, generators |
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

## Bounding volumes and meshes

Every `Hittable` may implement `bounding_box`. Planes are unbounded and
return false; everything else returns a world-space `AABB`, and `Instance`
bounds its child by transforming the eight box corners.

`BVH` is built top-down with a 12-bin surface area heuristic along the longest
centroid axis. It is stored as a flat depth-first array (the left child is
always `i + 1`), and traversal is iterative with a fixed stack, visiting the
nearer child first and shrinking the ray interval as hits are found. Leaves
hold at most four primitives unless the input is degenerate (identical
centroids), which falls back to a median split.

`Scene::build_accel` puts all bounded top-level objects in one BVH and keeps
unbounded ones (planes) in a side list. A `Mesh` owns a second, private BVH
over its triangles, which is why a model can be instanced many times without
rebuilding anything. `--no-bvh` (or `Scene::drop_accel`) turns every BVH off,
including those inside meshes, so equivalence with brute force can be tested:
the test suite renders the bundled scenes both ways and compares pixels.

`MeshData` is an indexed triangle soup with optional per-vertex normals and
UVs. `Mesh` wraps it; each triangle is a small `MeshTriangle` that stores only
its index. With smooth shading the interpolated normal is flipped to the same
side as the geometric normal, and the geometric normal alone decides
`front_face`, so dielectrics still know whether a ray is entering or leaving.
`obj.cpp` parses OBJ text into an `ObjModel` (raw arrays, groups, warnings) and
`obj_to_mesh` welds corners with the same (v, vt, vn) triple.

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
