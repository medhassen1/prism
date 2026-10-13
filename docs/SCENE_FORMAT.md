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
| `tonemap MODE`     | `none` (default), `reinhard` or `aces`          |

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
`expected a number for radius, got 'x'`, `radius must be positive`.
