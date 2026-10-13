# Prism

A dependency-free C++17 ray tracer. Prism renders scenes made of spheres,
planes, boxes and triangles with diffuse, metal, glass and emissive
materials, a thin-lens camera with depth of field, and writes PPM or PNG
images. Scenes are plain text files.

```bash
make            # build into build/
make test       # run the unit tests
./build/prism scenes/spheres.scene -o out.ppm -w 400 -s 50
```

See `docs/SCENE_FORMAT.md` for the scene language and `docs/ARCHITECTURE.md`
for how the renderer is put together.
