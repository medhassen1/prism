# Benchmarks

All numbers were measured on one machine and are best read as relative. They
come from the scripts in `scripts/`; rerun them to get your own.

- CPU: 13th Gen Intel Core i5-13420H (4 performance + 4 efficiency cores, 12
  hardware threads, 10 visible under WSL2), Release build with GCC.
- Other builds and test runs were using the same machine while these were
  taken (load average around 3), so expect noise of 10-20% between runs.

## Throughput

`scripts/bench_throughput.sh -w 240 -s 16 -j 1` renders each bundled scene on
one thread and reports camera paths per second. A path is one pixel sample and
can bounce up to the depth limit, so this is a renderer-specific figure and not
a raw ray count.

| scene        | pixels | time (s) | Mpaths/s |
| ------------ | -----: | -------: | -------: |
| `bvh_stress` | 32,400 |    0.825 |    0.628 |
| `cornell`    | 57,600 |    0.367 |    2.511 |
| `dof`        | 32,400 |    0.088 |    5.878 |
| `gallery`    | 32,400 |    0.093 |    5.553 |
| `lighting`   | 32,400 |    0.216 |    2.398 |
| `lights`     | 28,800 |    0.054 |    8.584 |
| `meshes`     | 32,400 |    0.477 |    1.087 |
| `models`     | 32,400 |    0.200 |    2.596 |
| `spheres`    | 32,400 |    0.085 |    6.122 |
| `textures`   | 32,400 |    0.249 |    2.079 |
| `triangles`  | 43,200 |    0.102 |    6.782 |

Scenes that are mostly open sky or a few primitives (`lights`, `spheres`,
`triangles`) are fastest. Closed rooms such as `cornell` keep rays bouncing
until the depth limit or Russian roulette ends them, and the 100k-triangle
`bvh_stress` scene pays for deep BVH traversal.

## BVH against brute force

`scripts/bench_bvh.sh` renders each scene at 80 pixels wide, one sample and
four bounces, once with the BVHs and once with `--no-bvh` (every object and
triangle tested for every ray). The script compares the two images byte for
byte and warns if they differ; they did not.

| scene        | triangles | BVH (s) | brute force (s) | speedup |
| ------------ | --------: | ------: | --------------: | ------: |
| `models`     |     4,462 |   0.013 |           0.322 |     25x |
| `meshes`     |    18,768 |   0.024 |           1.124 |     46x |
| `bvh_stress` |   104,736 |   0.104 |           8.426 |     81x |

Brute-force cost grows linearly with triangle count while the BVH grows
roughly logarithmically, so the gap widens as scenes get bigger. An earlier
run on a quieter machine gave 20x, 82x and 126x; the ratios move with load but
the trend does not.

## Thread scaling

`scripts/bench_threads.sh` renders the same image with different `-j` values
and also compares the output files. Rendering is split into 16x16 tiles, each
with its own random stream, so the image must not depend on the thread count.
It did not change in any run below.

`cornell`, 320 px wide, 48 spp:

| threads | time (s) | speedup | efficiency | image     |
| ------: | -------: | ------: | ---------: | --------- |
|       1 |    2.014 |   1.00x |       100% | reference |
|       2 |    1.029 |   1.96x |        98% | identical |
|       4 |    0.600 |   3.36x |        84% | identical |
|       8 |    0.412 |   4.89x |        61% | identical |
|      10 |    0.375 |   5.37x |        54% | identical |

`lights`, 400 px wide, 32 spp:

| threads | time (s) | speedup | efficiency | image     |
| ------: | -------: | ------: | ---------: | --------- |
|       1 |    0.297 |   1.00x |       100% | reference |
|       2 |    0.169 |   1.76x |        88% | identical |
|       4 |    0.087 |   3.43x |        86% | identical |
|       8 |    0.062 |   4.81x |        60% | identical |
|      10 |    0.060 |   4.98x |        50% | identical |

Scaling is close to linear up to four threads, then flattens: this CPU has four
fast cores and four slower efficiency cores, the machine was shared, and the
last tiles of a render leave some threads idle.

## Denoiser quality

`scripts/denoise_eval.sh` renders each scene at 1,500 samples as a converged
reference, then compares noisy and denoised renders at low sample counts using
PSNR (higher is better). Images are 160 px wide.

| scene | spp | noisy PSNR (dB) | denoised PSNR (dB) | gain (dB) |
| ----- | --- | --------------- | ------------------ | --------- |
| cornell | 4 | 11.8 | 19.1 | 7.2 |
| cornell | 8 | 12.4 | 23.1 | 10.7 |
| cornell | 16 | 13.5 | 25.3 | 11.7 |
| cornell | 32 | 15.5 | 26.3 | 10.7 |
| spheres | 4 | 31.5 | 37.4 | 5.9 |
| spheres | 8 | 35.2 | 38.3 | 3.0 |
| spheres | 16 | 38.5 | 39.4 | 0.9 |
| spheres | 32 | 41.6 | 40.0 | -1.6 |
| lighting | 4 | 19.0 | 28.7 | 9.8 |
| lighting | 8 | 22.6 | 29.4 | 6.7 |
| lighting | 16 | 25.8 | 30.0 | 4.2 |
| lighting | 32 | 28.8 | 30.1 | 1.3 |
| textures | 4 | 23.9 | 26.8 | 2.9 |
| textures | 8 | 27.0 | 29.0 | 2.0 |
| textures | 16 | 30.1 | 31.1 | 1.0 |
| textures | 32 | 33.2 | 32.4 | -0.7 |

The filter helps most where noise dominates (the lit, closed `cornell` scene).
Once a simple scene is already clean, at 32 samples on `spheres` or
`textures`, the filter's slight blur costs more than the noise it removes and
PSNR drops. Use `--denoise` for low sample counts and `--denoise-strength` to
tune it.

## Reproducing

```bash
make                                   # Release build into build/
scripts/bench_throughput.sh            # options: -w WIDTH -s SAMPLES -j THREADS [scene ...]
scripts/bench_bvh.sh                   # BVH vs --no-bvh
scripts/bench_threads.sh [scene] 1 2 4 8
scripts/denoise_eval.sh                # SCENES="cornell" SPPS="4 8" to narrow
build/prism scenes/bvh_stress.scene --stats
```
