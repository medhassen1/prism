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
- [ ] BVH acceleration
- [ ] Triangle meshes and OBJ loader
- [ ] Instancing with transforms

## Day 3 - Light transport
- [ ] Textures (checker, noise, image)
- [ ] Explicit light sampling
- [ ] Path tracing with Russian roulette

## Day 4 - Performance
- [ ] Multithreaded tiles
- [ ] Progressive output
- [ ] Denoise pass

## Day 5 - Release
- [ ] Benchmarks
- [ ] Documentation polish
- [ ] CI matrix and release builds
