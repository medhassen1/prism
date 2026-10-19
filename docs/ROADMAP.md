# Roadmap

## Day 1 - Core renderer
- [x] Scaffold, build, CI
- [x] Vec3, Ray, Interval, Mat4, RNG
- [x] Sphere, plane, triangle, box, disk, ring, cylinder, quad; hittable list; instances
- [x] Thin-lens camera
- [x] Lambertian, metal, dielectric, emissive materials
- [x] Tone mapping, PPM and PNG writers
- [x] Scene file parser, CLI (with ASCII preview and image stats), six example scenes
- [x] Unit tests and golden-image checksum

## Day 2 - Meshes
- [x] BVH acceleration (SAH, flat layout, scene-level and per-mesh)
- [x] Triangle meshes, smooth shading and OBJ loader
- [x] Mesh generators: icosphere, torus, grid
- [x] Instancing with transforms; identical meshes share one BVH
- [x] BVH equivalence tests, golden checksum, benchmark script

## Day 3 - Light transport
- [x] Textures (checker, UV checker, noise, image) and scene `texture` command
- [x] Explicit light sampling: point, spot and area lights with shadow rays
- [x] Iterative path tracing with Russian roulette

## Day 4 - Performance
- [x] Multithreaded tiles with per-tile random streams (output independent of thread count)
- [x] Progressive output: multi-pass rendering, snapshots, time budget
- [x] Edge-avoiding a-trous denoiser with albedo/normal/depth buffers, image metrics, post effects

## Day 5 - Release
- [x] Benchmarks: throughput, BVH speedup, thread scaling and denoiser quality (docs/BENCHMARKS.md)
- [x] Documentation: README, architecture, scene format and changelog brought up to date
- [x] CI matrix (GCC, Clang, macOS, sanitizers, TSan) and tag-driven release archives
