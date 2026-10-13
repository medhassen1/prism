# Benchmarks

Numbers come from `scripts/bench_bvh.sh`, which renders each scene at 80
pixels wide, one sample per pixel and four bounces, once with the BVHs and
once with `--no-bvh` (every object and triangle tested for every ray). The two
images are compared byte for byte; the script warns if they differ.

Machine: 13th Gen Intel Core i5-13420H under WSL2, single thread, Release
build. Treat the absolute times as relative, since other processes were
running; the speedups are what matter.

| scene        | triangles | BVH (s) | brute force (s) | speedup |
| ------------ | --------: | ------: | --------------: | ------: |
| `models`     |     4,462 |   0.019 |           0.386 |     20x |
| `meshes`     |    18,768 |   0.019 |           1.584 |     82x |
| `bvh_stress` |   104,736 |   0.079 |           9.976 |    126x |

Brute-force cost grows linearly with triangle count while the BVH grows
roughly logarithmically, so the gap widens as scenes get bigger. Building the
BVHs for `bvh_stress` (about 105k triangles) adds well under a second to
load time.

## Reproducing

```bash
make                       # Release build into build/
scripts/bench_bvh.sh       # the three scenes above
scripts/bench_bvh.sh scenes/spheres.scene   # any scene
build/prism scenes/bvh_stress.scene --stats  # acceleration structure statistics
```

`--stats` prints, for the scene-level BVH: node and leaf counts, depth, the
largest leaf, and the surface area heuristic's estimate of tests per ray. The
meshes inside have their own BVHs; those are summarised only by triangle
count.
