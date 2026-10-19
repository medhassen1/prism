# Scene format

A scene is a plain text file. Each line is one command; blank lines and
anything after `#` are ignored. Numbers are decimal; vectors are three
numbers separated by spaces. Names are single words.

Commands may appear in any order, but a material must be defined before a
shape uses it.

## Render hints

| command            | meaning                                         |
| ------------------ | ----------------------------------------------- |
| `image W H`        | default image size (a CLI `-w` overrides it)    |
| `samples N`        | default samples per pixel                       |
| `depth N`          | default maximum ray bounces                     |
| `tonemap MODE`     | `none` (default), `reinhard`, `aces` or `filmic` |
| `exposure STOPS`   | brightness in photographic stops, within 20 of 0 (default 0) |
| `bloom S [T [R]]`  | glow strength `S`, brightness threshold `T` (default 1) and blur radius `R` as a fraction of the width, up to 0.5 (default 0.03); 0 disables |
| `denoise MODE`     | `on` or `off`: filter noise by default (the CLI's `--denoise` and `--no-denoise` override it) |

## Background

```
background sky                       # default blue-white gradient
background color R G B               # flat colour (use 0 0 0 for emissive-only scenes)
background gradient BR BG BB TR TG TB   # bottom colour then top colour
```

## Camera

```
camera from X Y Z  at X Y Z  up X Y Z  fov DEG  aperture D  focus DIST
```

Every option is optional and they may appear in any order. Defaults: from
(0,0,0), at (0,0,-1), up (0,1,0), fov 40, aperture 0 (pinhole), focus equal
to the distance between `from` and `at`. `fov` is the vertical field of
view in degrees and must be between 0 and 180.

## Materials

```
material NAME lambertian R G B
material NAME metal R G B FUZZ        # FUZZ in [0, 1]
material NAME dielectric IOR          # 1.5 is glass, 1.33 is water
material NAME emissive R G B          # radiance; values above 1 are fine
```

## Textures

A texture is a colour that varies over a surface. Define it with a name, then use it in a material.

```
texture NAME solid R G B
texture NAME checker FREQ  R G B  R G B          # 3D checks in world space, FREQ cubes per unit
texture NAME uvchecker COLUMNS ROWS  R G B  R G B   # checks in the shape's (u, v) coordinates
texture NAME noise smooth|turbulence|marble SCALE  R G B  R G B
texture NAME image PATH [repeat|clamp]             # binary PPM (P6), relative to the scene file
```

`checker` follows the hit point, so it looks the same on every shape. `uvchecker` and `image` use
each shape's (u, v) surface coordinates: spheres use longitude/latitude, meshes interpolate the
OBJ `vt` values, planes tile in world units. Image pixels are read as gamma 2.0, the same
encoding the renderer writes. `noise` blends its two colours with Perlin noise sampled at
`SCALE * point`.

Use a texture by writing `texture NAME` where a material would take a colour:

```
material floor lambertian texture board
material shiny metal texture board 0.05     # fuzz follows the texture name
material screen emissive texture board
```

## Lights

Path tracing finds light by bouncing, which is slow to converge for small lights. Declaring a light
lets surfaces sample it directly with one shadow ray per bounce (next-event estimation).

```
light point POS  R G B                          # intensity; falls off with distance squared
light spot POS TARGET  R G B  INNER OUTER       # cone angles in degrees, smooth fade between
light area CORNER EDGE_U EDGE_V  R G B          # visible parallelogram, emits from both faces
```

Point and spot lights are invisible. An `area` light also adds the emitting quad to the scene, so
cameras, mirrors and glass see it. Plain `emissive` materials still work but are only found by
chance, so use `light area` for anything that should light the scene cleanly. `background sky`
and `gradient` act as an environment light reached by indirect bounces.

## Shapes

```
sphere   CX CY CZ  RADIUS  MATERIAL
plane    PX PY PZ  NX NY NZ  MATERIAL         # infinite
triangle AX AY AZ  BX BY BZ  CX CY CZ  MATERIAL
box      MINX MINY MINZ  MAXX MAXY MAXZ  MATERIAL
quad     CX CY CZ  UX UY UZ  VX VY VZ  MATERIAL   # parallelogram: corner and two edges
disk     CX CY CZ  NX NY NZ  RADIUS  MATERIAL
ring     CX CY CZ  NX NY NZ  OUTER INNER  MATERIAL
cylinder BX BY BZ  RADIUS HEIGHT  capped|open  MATERIAL   # axis along +Y
```

## Meshes

Triangle meshes are built into a BVH of their own, so even hundreds of
thousands of triangles stay fast. Identical mesh lines (same file or same
generator parameters, same material, same shading mode) share one mesh and one
BVH, so repeating a model is cheap.

```
mesh     PATH  MATERIAL  [flat|smooth]  [group NAME]  [fit SIZE]
icosphere CX CY CZ  RADIUS SUBDIVISIONS  MATERIAL  [flat|smooth]
torus    CX CY CZ  MAJOR MINOR  MATERIAL  [flat|smooth]
grid     CX CY CZ  SIZE CELLS  MATERIAL  [wave AMPLITUDE FREQUENCY]  [flat|smooth]
```

- `mesh` loads a Wavefront OBJ. `PATH` is relative to the scene file's
  directory. `v`, `vt`, `vn` and `f` are supported with every corner form
  (`v`, `v/vt`, `v//vn`, `v/vt/vn`), negative indices, and polygons of any size
  (fan-triangulated). `g` and `o` start groups; `group NAME` keeps only one.
  Other directives are ignored and reported as warnings on stderr.
  `fit SIZE` recentres the model on the origin and scales its longest side to
  `SIZE`.
- `icosphere` is a sphere made by subdividing an icosahedron. `SUBDIVISIONS`
  runs from 0 (20 triangles) to 7 (327,680); each level quadruples the count.
- `torus` lies around the Y axis; `MAJOR` is the centre-to-tube distance and
  `MINOR` is the tube radius. It has 64 by 32 segments.
- `grid` is a square in the XZ plane facing +Y with `CELLS` quads per side.
  `wave` displaces it by `AMPLITUDE * sin(FREQ * x) * cos(FREQ * z)`.
- `smooth` (the default) interpolates vertex normals when the mesh has them;
  OBJ files without `vn` get area-weighted vertex normals. `flat` shades each
  triangle with its own face normal.
- Generated meshes carry UV coordinates; OBJ meshes carry them when the file
  has `vt`.

Modifiers (below) apply after all mesh options. Meshes are always placed under
an instance transform, so `scale`, `rotate_*` and `translate` work as for any
shape.

## Modifiers

Any shape line may end with modifiers that place it under a transform. They
apply in the order written:

```
rotate_x DEG   rotate_y DEG   rotate_z DEG
scale X Y Z
translate X Y Z
```

Example: `box -1 0 -1  1 2 1  wood rotate_y 30 translate 4 0 0` spins the box
30 degrees about the Y axis through the origin, then moves it 4 units along X.

## Errors

Problems are reported as `FILE: line N: message` and the CLI exits with
status 3. Typical messages: `unknown command 'x'`, `unknown material 'x'`,
`expected a number for radius, got 'x'`, `radius must be positive`. OBJ problems
include the OBJ line: `line 12: in model.obj: line 40: vertex index 9 is out of
range (have 8)`.
