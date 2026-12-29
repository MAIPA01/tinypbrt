# The scene format of pbrt-v4 {#pbrt_v4_format}

The complete format of the `.pbrt` files of [pbrt-v4](https://github.com/mmp/pbrt-v4). It is taken from the source of
pbrt-v4 (commit `b606ad9`): where the [official documentation](https://pbrt.org/fileformat-v4) says something else, the
source is right, because it is what reads the files. The differences between pbrt-v4 and tinypbrt are listed
[at the end](#differences-of-tinypbrt).

A test (`tests/cpp/pbrt_v4_format_tests.cpp`) loads every example and checks every default value written as code (`40`).

## Text

A file is a list of tokens separated by spaces, tabs and new lines (`\n`, `\r`). A new line means nothing more than a space.

| Token           | Form                                                                                                      |
|-----------------|-----------------------------------------------------------------------------------------------------------|
| Comment         | from `#` to the end of the line                                                                           |
| String          | between `"` in one line, with the escapes `\b`, `\f`, `\n`, `\r`, `\t`, `\\`, `\'` and `\"`               |
| Bracket         | `[` and `]`                                                                                               |
| Everything else | a directive, a number, `true`, `false`, `All`, `StartTime` or `EndTime`: ends at a space, `"`, `[` or `]` |

- Names are case-sensitive (`Shape`, `"sphere"`), except the names of color spaces.
- A number is written like `1`, `-2`, `+3`, `.5`, `1.5e-3`. An `integer` has only a sign and digits: `1.0` is an error.
- Files are UTF-8 (names are normalized before they are compared), UTF-16 is an error.
- A file whose name ends with `.gz` is decompressed.

A whole scene:

```text
LookAt 0 0 -5  0 0 0  0 1 0       # the camera: eye, target, up
Camera "perspective" "float fov" 40
Film "rgb" "string filename" "sphere.exr" "integer xresolution" [ 640 ] "integer yresolution" [ 480 ]
WorldBegin
LightSource "infinite" "rgb L" [ .5 .5 .5 ]
AttributeBegin
    Material "diffuse" "rgb reflectance" [ .8 .1 .1 ]
    Translate 0 1 0
    Shape "sphere" "float radius" 2
AttributeEnd
```

## Parameters

Most directives have a list of parameters, in any order. A parameter is a string with its type and its name, and then its
values: `"float radius" 2`, `"point3 P" [ 0 0 0  1 0 0 ]`. Brackets are needed only around more than one value:
`2` and `[ 2 ]` are the same.

| Type                          | Values                                                                                                                                                                                 |
|-------------------------------|----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------|
| `integer`, `float`            | a number                                                                                                                                                                               |
| `bool`                        | `true` or `false`, without quotes                                                                                                                                                      |
| `string`                      | a string                                                                                                                                                                               |
| `point2`, `vector2`           | 2 numbers                                                                                                                                                                              |
| `point3`, `vector3`, `normal` | 3 numbers                                                                                                                                                                              |
| `rgb`                         | 3 numbers, not negative, in the current color space                                                                                                                                    |
| `blackbody`                   | a temperature in kelvins                                                                                                                                                               |
| `spectrum`                    | a name of a [spectrum](#names-of-spectra), a name of a file with a spectrum, or pairs of a wavelength in nanometers and a value: `[ 300 .3 400 .6 ]`, the wavelengths have to increase |
| `texture`                     | a name of a texture defined by `Texture`                                                                                                                                               |

The type has to be the one from the tables below: `"integer radius" 2` is an error when `radius` is a `float`. The tables use
these names for parameters which can have more types:

| Name in the tables | Types                                                                                |
|--------------------|--------------------------------------------------------------------------------------|
| spectrum           | `spectrum`, `rgb` or `blackbody`                                                     |
| float texture      | `float`, or `texture` with a name of a `"float"` texture                             |
| spectrum texture   | `spectrum`, `rgb` or `blackbody`, or `texture` with a name of a `"spectrum"` texture |
| own                | `float` in a `"float"` texture, spectrum in a `"spectrum"` texture                   |
| own texture        | float texture in a `"float"` texture, spectrum texture in a `"spectrum"` texture     |

- The default of a spectrum can be a number: a constant spectrum. There is no type to write it in a file, except
  a `spectrum` with two equal values (`[ 200 .5 900 .5 ]`).
- An `rgb` used as a reflectance (`reflectance`, `transmittance`, `albedo`) cannot be larger than 1.
- If a parameter is repeated, the last one is used. A parameter of a directive wins over the one from `Attribute`.
- A parameter which its directive does not read (e.g. a wrong name) is an error, except the ones from `Attribute`.
- A name of a file is relative to the directory of the main scene file, also in an included file.

## Directives

The *options* are before `WorldBegin`, the *world* is after it. Every scene has one `WorldBegin`. Every other directive is
optional; a later `Camera`, `Film`, `PixelFilter`, `Sampler`, `Integrator` or `Accelerator` replaces the former one.

| Directive                                                  | Where   | Meaning                                                                                                      |
|------------------------------------------------------------|---------|--------------------------------------------------------------------------------------------------------------|
| `Camera "type" parameters`                                 | options | the [camera](#camera); the current transform is the one from the world to the camera                         |
| `Film "type" parameters`                                   | options | the [image](#film)                                                                                           |
| `PixelFilter "type" parameters`                            | options | the [filter](#pixelfilter) of the image                                                                      |
| `Sampler "type" parameters`                                | options | the [sampler](#sampler)                                                                                      |
| `Integrator "type" parameters`                             | options | the [algorithm](#integrator)                                                                                 |
| `Accelerator "type" parameters`                            | options | the [structure](#accelerator) for the intersections                                                          |
| `TransformTimes start end`                                 | options | times of the start and the end transform, `0 1` by default                                                   |
| `WorldBegin`                                               | options | starts the world: the current transforms become the identity, both are active, defines `"world"`             |
| `AttributeBegin`, `AttributeEnd`                           | world   | saves and restores the [graphics state](#graphics-state)                                                     |
| `Shape "type" parameters`                                  | world   | adds a [shape](#shape)                                                                                       |
| `ObjectBegin "name"`, `ObjectEnd`                          | world   | the shapes between them are an object, which is not visible itself; saves and restores the graphics state    |
| `ObjectInstance "name"`                                    | world   | adds an object in the current transform                                                                      |
| `LightSource "type" parameters`                            | world   | adds a [light](#lightsource)                                                                                 |
| `AreaLightSource "type" parameters`                        | world   | the next shapes are [lights](#arealightsource)                                                               |
| `Material "type" parameters`                               | world   | the [material](#material) of the next shapes                                                                 |
| `MakeNamedMaterial "name" "string type" "type" parameters` | world   | defines a material with a name                                                                               |
| `NamedMaterial "name"`                                     | world   | the next shapes have this material                                                                           |
| `Texture "name" "float" "class" parameters`                | world   | defines a [texture](#texture) of numbers, with `"spectrum"` instead of `"float"` of colors                   |
| `ReverseOrientation`                                       | world   | turns the normals of the next shapes around                                                                  |
| `Import "file"`                                            | world   | reads a file with a copy of the graphics state: its changes and coordinate systems stay in it                |
| `Include "file"`                                           | both    | reads a file as if its text was here: it can even start or end in the middle of the parameters               |
| `MakeNamedMedium "name" "string type" "type" parameters`   | both    | defines a [medium](#makenamedmedium)                                                                         |
| `MediumInterface "inside" "outside"`                       | both    | the media of the next shapes, lights (outside) and camera (outside); one name is used for both, `""` is none |
| `Attribute "target" parameters`                            | both    | adds parameters to the next directives, target: `"shape"`, `"light"`, `"material"`, `"medium"`, `"texture"`  |
| `ColorSpace "name"`                                        | both    | the color space of the next `rgb`: `"srgb"` (default), `"rec2020"`, `"aces2065-1"`, `"dci-p3"`               |
| `Option "name" value`                                      | both    | an [option](#option) of the renderer                                                                         |
| `Identity`                                                 | both    | the identity                                                                                                 |
| `Translate x y z`                                          | both    | translation                                                                                                  |
| `Scale x y z`                                              | both    | scale                                                                                                        |
| `Rotate angle x y z`                                       | both    | rotation around an axis, in degrees                                                                          |
| `LookAt ex ey ez  lx ly lz  ux uy uz`                      | both    | from the world to a camera in `e`, looking at `l`, with `u` up (not parallel to the direction)               |
| `Transform [ 16 numbers ]`                                 | both    | replaces the current transform; column after column, the translation is in numbers 13 to 15                  |
| `ConcatTransform [ 16 numbers ]`                           | both    | multiplies by such a matrix                                                                                  |
| `CoordinateSystem "name"`                                  | both    | gives the current transforms a name                                                                          |
| `CoordSysTransform "name"`                                 | both    | the current transforms become the ones with this name (`"camera"` is defined by `Camera`)                    |
| `ActiveTransform All`                                      | both    | which transforms the next directives change: `All`, `StartTime` or `EndTime` (without quotes)                |

`TransformBegin` and `TransformEnd` are old names of `AttributeBegin` and `AttributeEnd`.

### Transforms

There are two current transforms, of the start and of the end of the time. They are equal until `ActiveTransform` is used,
then the camera, shapes and instances move. Textures, lights and media do not move, they have the start transform.
`Translate`, `Scale`, `Rotate`, `LookAt` and `ConcatTransform` multiply the current transform from the right, so the
last one is applied to the shape first. The coordinate system is left-handed.

### Graphics state

`AttributeBegin` and `ObjectBegin` save, `AttributeEnd` and `ObjectEnd` restore: both current transforms, `ActiveTransform`,
the material, `AreaLightSource`, `MediumInterface`, `ReverseOrientation`, `ColorSpace`, the parameters of `Attribute`.
Every one has to be closed before the end of the scene, or of the file for `Import`; blocks cannot cross each other.

At the start the material is `"diffuse"` and there are no area lights and no media. `WorldBegin` changes only the transforms.
Names (of materials, textures, media, objects, coordinate systems) are not a part of the state: they stay after
`AttributeEnd`.

### Names

- A material, medium or object can be defined only once, a texture once with `"float"` and once with `"spectrum"`.
- A name can be used before its definition, except: the materials of `"mix"` and the textures of a texture (only
  `"imagemap"` and `"ptex"` can be defined later).
- There are no objects and instances in an object.
- `AreaLightSource` does nothing for shapes in objects and for shapes with the material `"interface"`.

## Option

pbrt-v4 reads `Option "disablepixeljitter" true`: only the name, without a type. Its documentation has a type too
(`Option "bool disablepixeljitter" true`), which pbrt-v4 does not know and tinypbrt needs. `_` and `-` in the name and the
size of its letters do not matter to pbrt-v4.

| Name                      | Type      | Default         | Meaning                                                                    |
|---------------------------|-----------|-----------------|----------------------------------------------------------------------------|
| `disablepixeljitter`      | `bool`    | `false`         | samples in the centers of the pixels                                       |
| `disabletexturefiltering` | `bool`    | `false`         | textures without filtering                                                 |
| `disablewavelengthjitter` | `bool`    | `false`         | the same wavelengths for all samples                                       |
| `displacementedgescale`   | `float`   | `1`             | multiplies `edgelength` of `"plymesh"`                                     |
| `forcediffuse`            | `bool`    | `false`         | all materials are diffuse                                                  |
| `msereferenceimage`       | `string`  | none            | image to compute the error with                                            |
| `msereferenceout`         | `string`  | none            | file for the error                                                         |
| `pixelstats`              | `bool`    | `false`         | writes images with statistics of the pixels                                |
| `rendercoordsys`          | `string`  | `"cameraworld"` | coordinate system of the rendering: `"cameraworld"`, `"camera"`, `"world"` |
| `seed`                    | `integer` | `0`             | default `seed` of the samplers                                             |
| `wavefront`               | `bool`    | `false`         | the algorithm of the GPU also on the CPU                                   |

## Camera

Default: `"perspective"`.

### Every camera

```text
Camera "perspective"
```

| Parameter      | Type    | Default | Meaning                     |
|----------------|---------|---------|-----------------------------|
| `shutteropen`  | `float` | `0`     | time when the shutter opens |
| `shutterclose` | `float` | `1`     | time when it closes, later  |

### "perspective"

```text
Camera "perspective"
```

| Parameter          | Type    | Default                     | Meaning                                                      |
|--------------------|---------|-----------------------------|--------------------------------------------------------------|
| `fov`              | `float` | `90`                        | field of view in degrees along the shorter side of the image |
| `lensradius`       | `float` | `0`                         | radius of the lens, 0 is a pinhole (everything is sharp)     |
| `focaldistance`    | `float` | 1000000                     | distance of the sharp plane                                  |
| `frameaspectratio` | `float` | the one of the image        | width / height                                               |
| `screenwindow`     | `float` | -1 to 1 on the shorter side | 4 numbers: x0, x1, y0, y1 of the visible part of the screen  |

### "orthographic"

```text
Camera "orthographic" "float screenwindow" [ -2 2 -2 2 ]
```

`lensradius`, `focaldistance`, `frameaspectratio` and `screenwindow` like `"perspective"`.

### "spherical"

```text
Camera "spherical"
```

| Parameter | Type     | Default       | Meaning                                                       |
|-----------|----------|---------------|---------------------------------------------------------------|
| `mapping` | `string` | `"equalarea"` | how directions are put on the image, also `"equirectangular"` |

`lensradius`, `focaldistance`, `frameaspectratio` and `screenwindow` are allowed, but they change nothing.

### "realistic"

```text
Camera "realistic" "string lensfile" "wide.22mm.dat"
```

| Parameter          | Type     | Default  | Meaning                                                                             |
|--------------------|----------|----------|-------------------------------------------------------------------------------------|
| `lensfile`         | `string` | required | file with the lenses, 4 numbers for each                                            |
| `aperturediameter` | `float`  | `1`      | diameter of the aperture in millimeters                                             |
| `focusdistance`    | `float`  | `10`     | distance of the sharp plane                                                         |
| `aperture`         | `string` | a circle | shape of the aperture: `"gaussian"`, `"square"`, `"pentagon"`, `"star"` or an image |

## Film

Default: `"rgb"`. The `rgb` values of the image are in the color space which is current at `Film`.

### Every film

```text
Film "rgb"
```

| Parameter           | Type      | Default       | Meaning                                                                                        |
|---------------------|-----------|---------------|------------------------------------------------------------------------------------------------|
| `filename`          | `string`  | `"pbrt.exr"`  | file for the image, its extension is the format (only `.exr` for `"gbuffer"` and `"spectral"`) |
| `xresolution`       | `integer` | `1280`        | width                                                                                          |
| `yresolution`       | `integer` | `720`         | height                                                                                         |
| `cropwindow`        | `float`   | `[ 0 1 0 1 ]` | rendered part of the image: x0, x1, y0, y1 from 0 to 1                                         |
| `pixelbounds`       | `integer` | all           | rendered part in pixels: x0, x1, y0, y1; `cropwindow` wins over it                             |
| `diagonal`          | `float`   | `35`          | diagonal of the film in millimeters, for `"realistic"`                                         |
| `savefp16`          | `bool`    | `true`        | 16-bit floats in `.exr`, `false` for 32-bit ones                                               |
| `maxcomponentvalue` | `float`   | infinity      | samples with a larger component are scaled down to it                                          |
| `iso`               | `float`   | `100`         | sensitivity of the sensor                                                                      |
| `whitebalance`      | `float`   | `0`           | temperature of the white; 0 is none for `"cie1931"` and 6500 for other sensors                 |
| `sensor`            | `string`  | `"cie1931"`   | `"cie1931"` or a camera, see below                                                             |

Sensors: `"canon_eos_100d"`, `"canon_eos_1dx_mkii"`, `"canon_eos_200d"`, `"canon_eos_200d_mkii"`, `"canon_eos_5d"`,
`"canon_eos_5d_mkii"`, `"canon_eos_5d_mkiii"`, `"canon_eos_5d_mkiv"`, `"canon_eos_5ds"`, `"canon_eos_m"`,
`"hasselblad_l1d_20c"`, `"nikon_d810"`, `"nikon_d850"`, `"sony_ilce_6400"`, `"sony_ilce_7m3"`, `"sony_ilce_7rm3"`,
`"sony_ilce_9"`.

### "gbuffer"

```text
Film "gbuffer" "string filename" "features.exr"
```

| Parameter          | Type     | Default    | Meaning                                                                     |
|--------------------|----------|------------|-----------------------------------------------------------------------------|
| `coordinatesystem` | `string` | `"camera"` | coordinate system of the positions and normals in the image, also `"world"` |

### "spectral"

```text
Film "spectral"
```

| Parameter   | Type      | Default | Meaning                               |
|-------------|-----------|---------|---------------------------------------|
| `nbuckets`  | `integer` | `16`    | number of ranges of wavelengths       |
| `lambdamin` | `float`   | `360`   | lowest wavelength, not lower than 360 |
| `lambdamax` | `float`   | `830`   | highest one, not higher than 830      |

## PixelFilter

Default: `"gaussian"`. Every filter has `xradius` and `yradius`, half of its size in pixels.

### "box"

```text
PixelFilter "box"
```

| Parameter | Type    | Default | Meaning        |
|-----------|---------|---------|----------------|
| `xradius` | `float` | `0.5`   | half of width  |
| `yradius` | `float` | `0.5`   | half of height |

### "triangle"

```text
PixelFilter "triangle"
```

| Parameter | Type    | Default | Meaning        |
|-----------|---------|---------|----------------|
| `xradius` | `float` | `2`     | half of width  |
| `yradius` | `float` | `2`     | half of height |

### "gaussian"

```text
PixelFilter "gaussian"
```

| Parameter | Type    | Default | Meaning               |
|-----------|---------|---------|-----------------------|
| `xradius` | `float` | `1.5`   | half of width         |
| `yradius` | `float` | `1.5`   | half of height        |
| `sigma`   | `float` | `0.5`   | width of the Gaussian |

### "mitchell"

```text
PixelFilter "mitchell"
```

| Parameter | Type    | Default | Meaning             |
|-----------|---------|---------|---------------------|
| `xradius` | `float` | `2`     | half of width       |
| `yradius` | `float` | `2`     | half of height      |
| `B`       | `float` | 1/3     | shape of the filter |
| `C`       | `float` | 1/3     | shape of the filter |

### "sinc"

```text
PixelFilter "sinc"
```

| Parameter | Type    | Default | Meaning               |
|-----------|---------|---------|-----------------------|
| `xradius` | `float` | `4`     | half of width         |
| `yradius` | `float` | `4`     | half of height        |
| `tau`     | `float` | `3`     | number of the periods |

## Sampler

Default: `"zsobol"`. Every sampler has `seed` (`integer`, the default is the option `seed`).

### "zsobol", "paddedsobol", "sobol"

```text
Sampler "zsobol"
```

| Parameter       | Type      | Default      | Meaning                                                                |
|-----------------|-----------|--------------|------------------------------------------------------------------------|
| `pixelsamples`  | `integer` | `16`         | samples per pixel, best a power of 2; `"zsobol"` rounds it down to one |
| `randomization` | `string`  | `"fastowen"` | also `"none"`, `"permutedigits"`, `"owen"`                             |

### "halton"

```text
Sampler "halton"
```

| Parameter       | Type      | Default           | Meaning                                            |
|-----------------|-----------|-------------------|----------------------------------------------------|
| `pixelsamples`  | `integer` | `16`              | samples per pixel                                  |
| `randomization` | `string`  | `"permutedigits"` | also `"none"`, `"owen"` (there is no `"fastowen"`) |

### "pmj02bn"

```text
Sampler "pmj02bn"
```

| Parameter      | Type      | Default | Meaning                              |
|----------------|-----------|---------|--------------------------------------|
| `pixelsamples` | `integer` | `16`    | samples per pixel, best a power of 4 |

### "independent"

```text
Sampler "independent"
```

| Parameter      | Type      | Default | Meaning           |
|----------------|-----------|---------|-------------------|
| `pixelsamples` | `integer` | 4       | samples per pixel |

### "stratified"

```text
Sampler "stratified"
```

| Parameter  | Type      | Default | Meaning                                                               |
|------------|-----------|---------|-----------------------------------------------------------------------|
| `xsamples` | `integer` | `4`     | samples in x, a pixel has `xsamples` * `ysamples` (no `pixelsamples`) |
| `ysamples` | `integer` | `4`     | samples in y                                                          |
| `jitter`   | `bool`    | `true`  | random places of the samples                                          |

## Integrator

Default: `"volpath"`. `"bdpt"`, `"mlt"` and `"lightpath"` need the `"perspective"` camera. Media are rendered by `"volpath"`,
`"bdpt"`, `"mlt"` and `"simplevolpath"` (only media, without surfaces), the other ones ignore them.

### "volpath", "path"

```text
Integrator "path"
```

| Parameter      | Type      | Default | Meaning                                                                 |
|----------------|-----------|---------|-------------------------------------------------------------------------|
| `maxdepth`     | `integer` | `5`     | most reflections of a path                                              |
| `lightsampler` | `string`  | `"bvh"` | how lights are chosen, also `"uniform"`, `"power"`, `"exhaustive"`      |
| `regularize`   | `bool`    | `false` | makes materials rougher after the first reflection, against bright dots |

### "simplepath"

```text
Integrator "simplepath"
```

| Parameter      | Type      | Default | Meaning                    |
|----------------|-----------|---------|----------------------------|
| `maxdepth`     | `integer` | `5`     | most reflections of a path |
| `samplelights` | `bool`    | `true`  | samples the lights         |
| `samplebsdf`   | `bool`    | `true`  | samples the materials      |

### "simplevolpath", "randomwalk", "lightpath"

```text
Integrator "randomwalk"
```

| Parameter  | Type      | Default | Meaning                    |
|------------|-----------|---------|----------------------------|
| `maxdepth` | `integer` | `5`     | most reflections of a path |

### "ambientocclusion"

```text
Integrator "ambientocclusion"
```

| Parameter     | Type    | Default  | Meaning                       |
|---------------|---------|----------|-------------------------------|
| `cossample`   | `bool`  | `true`   | more samples along the normal |
| `maxdistance` | `float` | infinity | farther surfaces do not cover |

### "bdpt"

```text
Integrator "bdpt"
```

| Parameter             | Type      | Default | Meaning                                  |
|-----------------------|-----------|---------|------------------------------------------|
| `maxdepth`            | `integer` | `5`     | most reflections of a path               |
| `regularize`          | `bool`    | `false` | like in `"path"`                         |
| `visualizestrategies` | `bool`    | `false` | images of every strategy                 |
| `visualizeweights`    | `bool`    | `false` | images of every strategy with its weight |

### "mlt"

```text
Integrator "mlt"
```

| Parameter              | Type      | Default  | Meaning                            |
|------------------------|-----------|----------|------------------------------------|
| `maxdepth`             | `integer` | `5`      | most reflections of a path         |
| `bootstrapsamples`     | `integer` | `100000` | samples to find the first paths    |
| `chains`               | `integer` | `1000`   | number of Markov chains            |
| `mutationsperpixel`    | `integer` | `100`    | changes of paths per pixel         |
| `largestepprobability` | `float`   | `0.3`    | how often a path is completely new |
| `sigma`                | `float`   | `0.01`   | size of a small change             |
| `regularize`           | `bool`    | `false`  | like in `"path"`                   |

### "sppm"

```text
Integrator "sppm"
```

| Parameter             | Type      | Default           | Meaning                                    |
|-----------------------|-----------|-------------------|--------------------------------------------|
| `maxdepth`            | `integer` | `5`               | most reflections of a path                 |
| `photonsperiteration` | `integer` | `-1`              | -1: one for every pixel                    |
| `radius`              | `float`   | `1`               | first radius in which photons are searched |
| `seed`                | `integer` | the option `seed` | seed of the random numbers                 |

There is also `"function"`, which tests samplers and does not render a scene.

## Accelerator

Default: `"bvh"`.

### "bvh"

```text
Accelerator "bvh"
```

| Parameter      | Type      | Default | Meaning                               |
|----------------|-----------|---------|---------------------------------------|
| `maxnodeprims` | `integer` | `4`     | most shapes in a leaf                 |
| `splitmethod`  | `string`  | `"sah"` | also `"middle"`, `"equal"`, `"hlbvh"` |

### "kdtree"

```text
Accelerator "kdtree"
```

| Parameter       | Type      | Default | Meaning                                         |
|-----------------|-----------|---------|-------------------------------------------------|
| `intersectcost` | `integer` | `5`     | cost of an intersection                         |
| `traversalcost` | `integer` | `1`     | cost of a node                                  |
| `emptybonus`    | `float`   | `0.5`   | prefers empty nodes, from 0 to 1                |
| `maxprims`      | `integer` | `1`     | most shapes in a leaf                           |
| `maxdepth`      | `integer` | `-1`    | most levels, -1: chosen by the number of shapes |

## LightSource

`L` and `I` are normalized: a `spectrum` or `blackbody` gives only the color, the brightness is in `scale`, `power` or
`illuminance` (an `rgb` can also be brighter than 1). Their default is the illuminant of the color space (`"stdillum-D65"`
for `"srgb"`).

### Every light

```text
LightSource "point"
```

| Parameter | Type    | Default | Meaning                   |
|-----------|---------|---------|---------------------------|
| `scale`   | `float` | `1`     | multiplies the brightness |

### "point"

```text
LightSource "point"
```

| Parameter | Type     | Default     | Meaning                        |
|-----------|----------|-------------|--------------------------------|
| `I`       | spectrum | illuminant  | intensity                      |
| `from`    | `point3` | `[ 0 0 0 ]` | position                       |
| `power`   | `float`  | not used    | power in lumens instead of `I` |

### "spot"

```text
LightSource "spot"
```

| Parameter        | Type     | Default     | Meaning                                     |
|------------------|----------|-------------|---------------------------------------------|
| `I`              | spectrum | illuminant  | intensity                                   |
| `from`           | `point3` | `[ 0 0 0 ]` | position                                    |
| `to`             | `point3` | `[ 0 0 1 ]` | point in the middle of the light            |
| `coneangle`      | `float`  | `30`        | angle from the axis to the edge, in degrees |
| `conedeltaangle` | `float`  | `5`         | angle on which the edge gets dark           |
| `power`          | `float`  | not used    | power in lumens                             |

### "distant"

```text
LightSource "distant"
```

| Parameter     | Type     | Default     | Meaning                              |
|---------------|----------|-------------|--------------------------------------|
| `L`           | spectrum | illuminant  | radiance                             |
| `from`        | `point3` | `[ 0 0 0 ]` | the direction is from `from` to `to` |
| `to`          | `point3` | `[ 0 0 1 ]` | the direction is from `from` to `to` |
| `illuminance` | `float`  | not used    | illuminance in luxes                 |

### "infinite"

```text
LightSource "infinite" "string filename" "sky.exr"
```

| Parameter     | Type     | Default    | Meaning                                                                      |
|---------------|----------|------------|------------------------------------------------------------------------------|
| `L`           | spectrum | illuminant | radiance, not together with `filename`                                       |
| `filename`    | `string` | none       | square image in the equal-area mapping                                       |
| `portal`      | `point3` | none       | 4 corners of a window through which the light comes, needs `L` or `filename` |
| `illuminance` | `float`  | not used   | illuminance in luxes                                                         |

### "projection"

```text
LightSource "projection" "string filename" "slide.png"
```

| Parameter  | Type     | Default  | Meaning                                                      |
|------------|----------|----------|--------------------------------------------------------------|
| `filename` | `string` | required | projected image                                              |
| `fov`      | `float`  | `90`     | field of view in degrees along the shorter side of the image |
| `power`    | `float`  | not used | power in lumens                                              |

### "goniometric"

```text
LightSource "goniometric" "string filename" "lamp.exr"
```

| Parameter  | Type     | Default    | Meaning                                                          |
|------------|----------|------------|------------------------------------------------------------------|
| `filename` | `string` | none       | square image in the equal-area mapping, multiplies the intensity |
| `I`        | spectrum | illuminant | intensity                                                        |
| `power`    | `float`  | not used   | power in lumens                                                  |

## AreaLightSource

There is one type, `"diffuse"`.

### "diffuse" area light

```text
AreaLightSource "diffuse"
```

| Parameter  | Type     | Default    | Meaning                                           |
|------------|----------|------------|---------------------------------------------------|
| `L`        | spectrum | illuminant | radiance, not together with `filename`            |
| `filename` | `string` | none       | image of the radiance, on the texture coordinates |
| `scale`    | `float`  | `1`        | multiplies the brightness                         |
| `power`    | `float`  | not used   | power in lumens                                   |
| `twosided` | `bool`   | `false`    | light on both sides                               |

## MakeNamedMedium

`"string type"` is the type of the medium. `sigma_a` is the absorption and `sigma_s` the scattering per unit of length.

### "homogeneous"

```text
MakeNamedMedium "fog" "string type" "homogeneous"
```

| Parameter | Type     | Default | Meaning                                                               |
|-----------|----------|---------|-----------------------------------------------------------------------|
| `sigma_a` | spectrum | `1`     | absorption                                                            |
| `sigma_s` | spectrum | `1`     | scattering                                                            |
| `preset`  | `string` | none    | name of a [measured medium](#names-of-measured-media) instead of them |
| `scale`   | `float`  | `1`     | multiplies `sigma_a` and `sigma_s`                                    |
| `g`       | `float`  | `0`     | from -1 (light goes back) through 0 (everywhere) to 1 (forward)       |
| `Le`      | spectrum | none    | emission                                                              |
| `Lescale` | `float`  | `1`     | multiplies `Le`                                                       |

### "uniformgrid"

```text
MakeNamedMedium "smoke" "string type" "uniformgrid" "integer nx" 2 "float density" [ 0 1 ]
```

| Parameter           | Type      | Default     | Meaning                                                               |
|---------------------|-----------|-------------|-----------------------------------------------------------------------|
| `density`           | `float`   | required    | `nx` * `ny` * `nz` values, x changes first                            |
| `nx`, `ny`, `nz`    | `integer` | 1           | size of the grid                                                      |
| `p0`                | `point3`  | `[ 0 0 0 ]` | corner of the grid                                                    |
| `p1`                | `point3`  | `[ 1 1 1 ]` | opposite corner                                                       |
| `sigma_a`           | spectrum  | `1`         | absorption, multiplied by the density                                 |
| `sigma_s`           | spectrum  | `1`         | scattering, multiplied by the density                                 |
| `scale`             | `float`   | `1`         | multiplies `sigma_a` and `sigma_s`                                    |
| `g`                 | `float`   | `0`         | like in `"homogeneous"`                                               |
| `Le`                | spectrum  | none        | emission, not together with `temperature`                             |
| `Lescale`           | `float`   | 1           | `nx` * `ny` * `nz` values which multiply `Le`                         |
| `temperature`       | `float`   | none        | `nx` * `ny` * `nz` temperatures in kelvins: emission of a black body  |
| `temperaturescale`  | `float`   | `1`         | multiplies the temperatures                                           |
| `temperatureoffset` | `float`   | `0`         | subtracted from the temperatures; the old name is `temperaturecutoff` |

### "rgbgrid"

```text
MakeNamedMedium "smoke" "string type" "rgbgrid" "rgb sigma_a" [ 1 .5 .2 ] "rgb sigma_s" [ 1 1 1 ]
```

| Parameter        | Type      | Default         | Meaning                                       |
|------------------|-----------|-----------------|-----------------------------------------------|
| `sigma_a`        | `rgb`     | one is required | `nx` * `ny` * `nz` absorptions                |
| `sigma_s`        | `rgb`     | one is required | `nx` * `ny` * `nz` scatterings                |
| `Le`             | `rgb`     | none            | `nx` * `ny` * `nz` emissions, needs `sigma_a` |
| `nx`, `ny`, `nz` | `integer` | `1`             | size of the grid                              |
| `p0`             | `point3`  | `[ 0 0 0 ]`     | corner of the grid                            |
| `p1`             | `point3`  | `[ 1 1 1 ]`     | opposite corner                               |
| `scale`          | `float`   | `1`             | multiplies `sigma_a` and `sigma_s`            |
| `Lescale`        | `float`   | `1`             | multiplies `Le`                               |
| `g`              | `float`   | `0`             | like in `"homogeneous"`                       |

### "cloud"

```text
MakeNamedMedium "cloud" "string type" "cloud"
```

| Parameter   | Type     | Default     | Meaning                         |
|-------------|----------|-------------|---------------------------------|
| `density`   | `float`  | `1`         | density                         |
| `wispiness` | `float`  | `1`         | how much the cloud is distorted |
| `frequency` | `float`  | `5`         | frequency of the noise          |
| `p0`        | `point3` | `[ 0 0 0 ]` | corner of the cloud             |
| `p1`        | `point3` | `[ 1 1 1 ]` | opposite corner                 |
| `sigma_a`   | spectrum | `1`         | absorption                      |
| `sigma_s`   | spectrum | `1`         | scattering                      |
| `g`         | `float`  | `0`         | like in `"homogeneous"`         |

### "nanovdb"

```text
MakeNamedMedium "fire" "string type" "nanovdb" "string filename" "fire.nvdb"
```

| Parameter           | Type     | Default         | Meaning                                                      |
|---------------------|----------|-----------------|--------------------------------------------------------------|
| `filename`          | `string` | required        | NanoVDB file                                                 |
| `gridname`          | `string` | `"density"`     | grid with the density                                        |
| `temperaturename`   | `string` | `"temperature"` | grid with the temperature, it can be missing                 |
| `sigma_a`           | spectrum | `1`             | absorption, multiplied by the density                        |
| `sigma_s`           | spectrum | `1`             | scattering, multiplied by the density                        |
| `scale`             | `float`  | `1`             | multiplies `sigma_a` and `sigma_s`                           |
| `g`                 | `float`  | `0`             | like in `"homogeneous"`                                      |
| `Lescale`           | `float`  | `1`             | multiplies the emission of the temperature                   |
| `temperaturescale`  | `float`  | `1`             | like in `"uniformgrid"`                                      |
| `temperatureoffset` | `float`  | `0`             | like in `"uniformgrid"`, the old name is `temperaturecutoff` |

## Material

### Parameters of more materials

```text
Material "dielectric"
```

| Parameter                                          | Type          | Default     | Materials                                                                                               |
|----------------------------------------------------|---------------|-------------|---------------------------------------------------------------------------------------------------------|
| `displacement` (bumps, without moving the surface) | float texture | none        | all without `"hair"`, `"mix"` and `"interface"`                                                         |
| `normalmap` (image with normals)                   | `string`      | none        | all without `"hair"`, `"mix"` and `"interface"`; wins over `displacement`                               |
| `roughness`                                        | float texture | `0`         | `"dielectric"`, `"conductor"`, `"coateddiffuse"`, `"subsurface"`; 0 is smooth                           |
| `uroughness`, `vroughness` (along u and v)         | float texture | `roughness` | the same ones                                                                                           |
| `remaproughness`                                   | `bool`        | `true`      | the same ones and `"coatedconductor"`; `true`: roughness from 0 to 1, `false`: alpha of the microfacets |

### "diffuse"

```text
Material "diffuse"
```

| Parameter     | Type             | Default | Meaning |
|---------------|------------------|---------|---------|
| `reflectance` | spectrum texture | `0.5`   | color   |

### "diffusetransmission"

```text
Material "diffusetransmission"
```

| Parameter       | Type             | Default | Meaning                               |
|-----------------|------------------|---------|---------------------------------------|
| `reflectance`   | spectrum texture | `0.25`  | color of the reflected light          |
| `transmittance` | spectrum texture | `0.25`  | color of the light which goes through |
| `scale`         | `float`          | `1`     | multiplies both                       |

### "dielectric", "thindielectric"

```text
Material "dielectric"
```

| Parameter | Type                | Default | Meaning                                                                              |
|-----------|---------------------|---------|--------------------------------------------------------------------------------------|
| `eta`     | `float` or spectrum | `1.5`   | index of refraction, a spectrum makes a rainbow; `"thindielectric"` has no roughness |

### "conductor"

```text
Material "conductor"
```

| Parameter     | Type             | Default          | Meaning                                        |
|---------------|------------------|------------------|------------------------------------------------|
| `eta`         | spectrum texture | `"metal-Cu-eta"` | index of refraction                            |
| `k`           | spectrum texture | `"metal-Cu-k"`   | absorption                                     |
| `reflectance` | spectrum texture | none             | color, instead of `eta` and `k` (not together) |

### "coateddiffuse"

```text
Material "coateddiffuse"
```

A `"diffuse"` surface under a `"dielectric"` layer, the roughness is the one of the layer.

| Parameter     | Type                | Default | Meaning                                     |
|---------------|---------------------|---------|---------------------------------------------|
| `reflectance` | spectrum texture    | `0.5`   | color of the surface                        |
| `eta`         | `float` or spectrum | `1.5`   | index of refraction of the layer            |
| `thickness`   | float texture       | `0.01`  | thickness of the layer                      |
| `albedo`      | spectrum texture    | `0`     | color of the medium between them, 0 is none |
| `g`           | float texture       | `0`     | `g` of this medium                          |
| `maxdepth`    | `integer`           | `10`    | most reflections between them               |
| `nsamples`    | `integer`           | `1`     | samples of the light between them           |

### "coatedconductor"

```text
Material "coatedconductor"
```

A `"conductor"` under a `"dielectric"` layer. `remaproughness` is for both.

| Parameter                                      | Type                | Default               | Meaning                                             |
|------------------------------------------------|---------------------|-----------------------|-----------------------------------------------------|
| `interface.roughness`                          | float texture       | `0`                   | roughness of the layer                              |
| `interface.uroughness`, `interface.vroughness` | float texture       | `interface.roughness` | roughness of the layer along u and v                |
| `interface.eta`                                | `float` or spectrum | `1.5`                 | index of refraction of the layer                    |
| `conductor.eta`                                | spectrum texture    | `"metal-Cu-eta"`      | index of refraction of the conductor                |
| `conductor.k`                                  | spectrum texture    | `"metal-Cu-k"`        | absorption of the conductor                         |
| `reflectance`                                  | spectrum texture    | none                  | color, instead of `conductor.eta` and `conductor.k` |
| `conductor.roughness`                          | float texture       | `0`                   | roughness of the conductor                          |
| `conductor.uroughness`, `conductor.vroughness` | float texture       | `conductor.roughness` | roughness of the conductor along u and v            |
| `thickness`                                    | float texture       | `0.01`                | like in `"coateddiffuse"`                           |
| `albedo`                                       | spectrum texture    | `0`                   | like in `"coateddiffuse"`                           |
| `g`                                            | float texture       | `0`                   | like in `"coateddiffuse"`                           |
| `maxdepth`                                     | `integer`           | `10`                  | like in `"coateddiffuse"`                           |
| `nsamples`                                     | `integer`           | `1`                   | like in `"coateddiffuse"`                           |

### "subsurface"

```text
Material "subsurface"
```

The medium under the surface is described in one of four ways, the first one which is given: `name`, `sigma_a` and
`sigma_s` (both), `reflectance` and `mfp`, nothing.

| Parameter     | Type             | Default                | Meaning                                                              |
|---------------|------------------|------------------------|----------------------------------------------------------------------|
| `name`        | `string`         | none                   | name of a [measured medium](#names-of-measured-media), `g` is 0 then |
| `sigma_a`     | spectrum texture | rgb .0011 .0024 .014   | absorption per millimeter                                            |
| `sigma_s`     | spectrum texture | rgb 2.55 3.21 3.77     | scattering per millimeter                                            |
| `reflectance` | spectrum texture | none                   | color                                                                |
| `mfp`         | spectrum texture | 1 (with `reflectance`) | mean distance between scatterings                                    |
| `scale`       | `float`          | `1`                    | multiplies `sigma_a` and `sigma_s`                                   |
| `eta`         | `float`          | `1.33`                 | index of refraction                                                  |
| `g`           | `float`          | `0`                    | `g` of the medium                                                    |

### "hair"

```text
Material "hair"
```

For `"curve"` shapes. The color is `sigma_a`, `reflectance` or `eumelanin` and `pheomelanin`, the first one which is given.

| Parameter     | Type             | Default                                        | Meaning                               |
|---------------|------------------|------------------------------------------------|---------------------------------------|
| `sigma_a`     | spectrum texture | none                                           | absorption                            |
| `reflectance` | spectrum texture | none                                           | color; the old name is `color`        |
| `eumelanin`   | float texture    | 1.3 if no color is given, 0 with `pheomelanin` | brown and black pigment               |
| `pheomelanin` | float texture    | none                                           | red pigment                           |
| `eta`         | float texture    | `1.55`                                         | index of refraction                   |
| `beta_m`      | float texture    | `0.3`                                          | roughness along the hair, from 0 to 1 |
| `beta_n`      | float texture    | `0.3`                                          | roughness around it, from 0 to 1      |
| `alpha`       | float texture    | `2`                                            | angle of the scales in degrees        |

### "measured"

```text
Material "measured" "string filename" "paint.bsdf"
```

| Parameter  | Type     | Default  | Meaning                         |
|------------|----------|----------|---------------------------------|
| `filename` | `string` | required | file with the measured material |

### "mix"

```text
MakeNamedMaterial "red" "string type" "diffuse" "rgb reflectance" [ 1 0 0 ]
MakeNamedMaterial "gold" "string type" "conductor" "spectrum eta" "metal-Au-eta" "spectrum k" "metal-Au-k"
Material "mix" "string materials" [ "red" "gold" ]
```

| Parameter   | Type          | Default  | Meaning                                                |
|-------------|---------------|----------|--------------------------------------------------------|
| `materials` | `string`      | required | names of 2 materials defined before, not `"interface"` |
| `amount`    | float texture | `0.5`    | 0 is only the first one, 1 only the second             |

### "interface"

```text
Material "interface"
```

A surface which is not there: only a border between media. The old names are `""` and `"none"`.

## Texture

`Texture "name" "float" "class"` or `Texture "name" "spectrum" "class"`. The current transform is the one from the texture
to the world.

### Mapping

```text
Texture "t" "float" "dots"
```

`"bilerp"`, `"checkerboard"` with `dimension` 2, `"dots"` and `"imagemap"` need two coordinates:

| Parameter          | Type      | Default   | Meaning                                                                            |
|--------------------|-----------|-----------|------------------------------------------------------------------------------------|
| `mapping`          | `string`  | `"uv"`    | `"uv"` of the shape, `"spherical"`, `"cylindrical"`, `"planar"`: from the position |
| `uscale`, `vscale` | `float`   | `1`       | only `"uv"`: multiplies the coordinates                                            |
| `udelta`, `vdelta` | `float`   | `0`       | `"uv"` and `"planar"`: added to the coordinates                                    |
| `v1`               | `vector3` | (1, 0, 0) | only `"planar"`: direction of u                                                    |
| `v2`               | `vector3` | (0, 1, 0) | only `"planar"`: direction of v                                                    |

### "constant"

```text
Texture "t" "float" "constant"
```

| Parameter | Type | Default | Meaning   |
|-----------|------|---------|-----------|
| `value`   | own  | `1`     | the value |

### "scale"

```text
Texture "t" "float" "scale"
```

| Parameter | Type          | Default | Meaning       |
|-----------|---------------|---------|---------------|
| `tex`     | own texture   | `1`     | the value     |
| `scale`   | float texture | `1`     | multiplies it |

### "mix"

```text
Texture "t" "float" "mix"
```

| Parameter | Type          | Default | Meaning              |
|-----------|---------------|---------|----------------------|
| `tex1`    | own texture   | `0`     | value for `amount` 0 |
| `tex2`    | own texture   | `1`     | value for `amount` 1 |
| `amount`  | float texture | `0.5`   | from 0 to 1          |

### "directionmix"

```text
Texture "t" "float" "directionmix"
```

| Parameter | Type        | Default     | Meaning                                               |
|-----------|-------------|-------------|-------------------------------------------------------|
| `tex1`    | own texture | `0`         | value where the normal is along `dir` (or against it) |
| `tex2`    | own texture | `1`         | value where it is perpendicular                       |
| `dir`     | `vector3`   | `[ 0 1 0 ]` | the direction                                         |

### "bilerp"

```text
Texture "t" "float" "bilerp"
```

| Parameter | Type | Default | Meaning               |
|-----------|------|---------|-----------------------|
| `v00`     | own  | `0`     | value in u = 0, v = 0 |
| `v01`     | own  | `1`     | value in u = 0, v = 1 |
| `v10`     | own  | `0`     | value in u = 1, v = 0 |
| `v11`     | own  | `1`     | value in u = 1, v = 1 |

### "checkerboard"

```text
Texture "t" "float" "checkerboard"
```

| Parameter   | Type        | Default | Meaning                    |
|-------------|-------------|---------|----------------------------|
| `dimension` | `integer`   | `2`     | 2 or 3, squares or cubes   |
| `tex1`      | own texture | `1`     | value of the first squares |
| `tex2`      | own texture | `0`     | value of the second ones   |

### "dots"

```text
Texture "t" "float" "dots"
```

| Parameter | Type        | Default | Meaning            |
|-----------|-------------|---------|--------------------|
| `inside`  | own texture | `1`     | value in the dots  |
| `outside` | own texture | `0`     | value between them |

### "imagemap"

```text
Texture "t" "spectrum" "imagemap" "string filename" "wood.png"
```

| Parameter       | Type     | Default                                | Meaning                                                                |
|-----------------|----------|----------------------------------------|------------------------------------------------------------------------|
| `filename`      | `string` | required                               | the image                                                              |
| `filter`        | `string` | `"bilinear"`                           | also `"point"`, `"trilinear"`, `"ewa"` (or `"EWA"`)                    |
| `maxanisotropy` | `float`  | `8`                                    | for `"ewa"`                                                            |
| `wrap`          | `string` | `"repeat"`                             | outside of the image: also `"black"`, `"clamp"`, `"octahedralsphere"`  |
| `scale`         | `float`  | `1`                                    | multiplies the value                                                   |
| `invert`        | `bool`   | `false`                                | 1 - value, after `scale`                                               |
| `encoding`      | `string` | sRGB for .png, linear for other images | of 8-bit images: `"sRGB"`, `"linear"` or `"gamma 2.2"` with any number |

### "ptex"

```text
Texture "t" "spectrum" "ptex" "string filename" "teapot.ptx"
```

| Parameter  | Type     | Default       | Meaning              |
|------------|----------|---------------|----------------------|
| `filename` | `string` | required      | Ptex file            |
| `encoding` | `string` | `"gamma 2.2"` | like in `"imagemap"` |
| `scale`    | `float`  | `1`           | multiplies the value |

### "fbm", "wrinkled"

```text
Texture "t" "float" "fbm"
```

Only `"float"`.

| Parameter   | Type      | Default | Meaning                            |
|-------------|-----------|---------|------------------------------------|
| `octaves`   | `integer` | `8`     | number of added noises             |
| `roughness` | `float`   | `0.5`   | how much smaller every next one is |

### "windy"

```text
Texture "t" "float" "windy"
```

Only `"float"`, without parameters.

### "marble"

```text
Texture "t" "spectrum" "marble"
```

Only `"spectrum"`.

| Parameter   | Type      | Default | Meaning                            |
|-------------|-----------|---------|------------------------------------|
| `octaves`   | `integer` | `8`     | number of added noises             |
| `roughness` | `float`   | `0.5`   | how much smaller every next one is |
| `scale`     | `float`   | `1`     | multiplies the position            |
| `variation` | `float`   | `0.2`   | size of the noise                  |

## Shape

### Every shape

```text
Shape "sphere"
```

| Parameter | Type          | Default | Meaning                                        |
|-----------|---------------|---------|------------------------------------------------|
| `alpha`   | float texture | `1`     | 0 cuts the shape out, between 0 and 1 randomly |

### "sphere"

```text
Shape "sphere"
```

| Parameter | Type    | Default   | Meaning                            |
|-----------|---------|-----------|------------------------------------|
| `radius`  | `float` | `1`       | radius                             |
| `zmin`    | `float` | -`radius` | the sphere is cut below it         |
| `zmax`    | `float` | +`radius` | and above it                       |
| `phimax`  | `float` | `360`     | angle around the z axis in degrees |

### "cylinder"

```text
Shape "cylinder"
```

| Parameter | Type    | Default | Meaning                            |
|-----------|---------|---------|------------------------------------|
| `radius`  | `float` | `1`     | radius                             |
| `zmin`    | `float` | `-1`    | bottom                             |
| `zmax`    | `float` | `1`     | top                                |
| `phimax`  | `float` | `360`   | angle around the z axis in degrees |

### "disk"

```text
Shape "disk"
```

| Parameter     | Type    | Default | Meaning                            |
|---------------|---------|---------|------------------------------------|
| `radius`      | `float` | `1`     | radius                             |
| `innerradius` | `float` | `0`     | radius of the hole                 |
| `height`      | `float` | `0`     | position on the z axis             |
| `phimax`      | `float` | `360`   | angle around the z axis in degrees |

### "trianglemesh"

```text
Shape "trianglemesh" "integer indices" [ 0 1 2  0 2 3 ] "point3 P" [ 0 0 0  1 0 0  1 1 0  0 1 0 ]
```

| Parameter     | Type      | Default                         | Meaning                                   |
|---------------|-----------|---------------------------------|-------------------------------------------|
| `P`           | `point3`  | required                        | vertices                                  |
| `indices`     | `integer` | `[ 0 1 2 ]` only for 3 vertices | 3 vertices of every triangle, from 0      |
| `N`           | `normal`  | none                            | normal of every vertex                    |
| `S`           | `vector3` | none                            | tangent of every vertex                   |
| `uv`          | `point2`  | none                            | texture coordinates of every vertex       |
| `faceIndices` | `integer` | none                            | a number of every triangle (for `"ptex"`) |

`N`, `S`, `uv` and `faceIndices` with a wrong number of values and the last `indices` which do not make a triangle are
discarded. An index of a missing vertex is an error.

### "bilinearmesh"

```text
Shape "bilinearmesh" "point3 P" [ 0 0 0  1 0 0  0 1 0  1 1 0 ]
```

Patches with 4 corners, in the order (0, 0), (1, 0), (0, 1), (1, 1) of u and v (not around the patch).

| Parameter          | Type      | Default                           | Meaning                                                                      |
|--------------------|-----------|-----------------------------------|------------------------------------------------------------------------------|
| `P`                | `point3`  | required                          | vertices                                                                     |
| `indices`          | `integer` | `[ 0 1 2 3 ]` only for 4 vertices | 4 vertices of every patch, from 0                                            |
| `N`                | `normal`  | none                              | normal of every vertex                                                       |
| `uv`               | `point2`  | none                              | texture coordinates of every vertex                                          |
| `faceIndices`      | `integer` | none                              | a number of every patch (for `"ptex"`)                                       |
| `emissionfilename` | `string`  | none                              | image of the light of the patch, only to sample it; ignored if there is `uv` |

### "curve"

```text
Shape "curve" "point3 P" [ 0 0 0  1 0 0  1 1 0  0 1 0 ]
```

| Parameter    | Type      | Default            | Meaning                                                                                                         |
|--------------|-----------|--------------------|-----------------------------------------------------------------------------------------------------------------|
| `P`          | `point3`  | required           | control points: `degree` + 1 for the first segment, `degree` (`"bezier"`) or 1 (`"bspline"`) for every next one |
| `basis`      | `string`  | `"bezier"`         | also `"bspline"`                                                                                                |
| `degree`     | `integer` | `3`                | 2 or 3                                                                                                          |
| `type`       | `string`  | `"flat"`           | `"flat"` (turned to the ray), `"cylinder"` (looks round), `"ribbon"` (turned by `N`)                            |
| `N`          | `normal`  | none               | only and always with `"ribbon"`: one more than the segments                                                     |
| `width`      | `float`   | `1`                | width                                                                                                           |
| `width0`     | `float`   | the one of `width` | width at the start                                                                                              |
| `width1`     | `float`   | the one of `width` | width at the end                                                                                                |
| `splitdepth` | `integer` | `3`                | every segment is split into 2^`splitdepth` parts, only for speed                                                |

### "plymesh"

```text
Shape "plymesh" "string filename" "dragon.ply.gz"
```

| Parameter      | Type      | Default  | Meaning                                                 |
|----------------|-----------|----------|---------------------------------------------------------|
| `filename`     | `string`  | required | PLY file, also `.gz`, with triangles and quads          |
| `displacement` | `texture` | none     | `"float"` texture, moves the vertices along the normals |
| `edgelength`   | `float`   | `1`      | longer edges are split before that                      |

### "loopsubdiv"

```text
Shape "loopsubdiv" "integer indices" [ 0 1 2 ] "point3 P" [ 0 0 0  1 0 0  0 1 0 ]
```

| Parameter | Type      | Default  | Meaning                              |
|-----------|-----------|----------|--------------------------------------|
| `P`       | `point3`  | required | vertices                             |
| `indices` | `integer` | required | 3 vertices of every triangle, from 0 |
| `levels`  | `integer` | `3`      | how many times the mesh is divided   |
| `scheme`  | `string`  | `"loop"` | read, but changes nothing            |

## Names of spectra

- Glass (index of refraction): `"glass-BK7"`, `"glass-BAF10"`, `"glass-FK51A"`, `"glass-LASF9"`, `"glass-F5"`, `"glass-F10"`,
  `"glass-F11"`.
- Metals (`-eta` and `-k`): `"metal-Ag-eta"`, `"metal-Ag-k"`, `"metal-Al-eta"`, `"metal-Al-k"`, `"metal-Au-eta"`,
  `"metal-Au-k"`, `"metal-Cu-eta"`, `"metal-Cu-k"`, `"metal-CuZn-eta"`, `"metal-CuZn-k"`, `"metal-MgO-eta"`,
  `"metal-MgO-k"`, `"metal-TiO2-eta"`, `"metal-TiO2-k"`.
- Light: `"stdillum-A"`, `"stdillum-D50"`, `"stdillum-D65"`, `"stdillum-F1"` to `"stdillum-F12"`, `"illum-acesD60"`.

A file with a spectrum has pairs of a wavelength and a value, with comments after `#`.

## Names of measured media

`"Apple"`, `"Chicken1"`, `"Chicken2"`, `"Cream"`, `"Ketchup"`, `"Marble"`, `"Potato"`, `"Skimmilk"`, `"Skin1"`, `"Skin2"`,
`"Spectralon"`, `"Wholemilk"`, `"Lowfat Milk"`, `"Reduced Milk"`, `"Regular Milk"`, `"Espresso"`, `"Mint Mocha Coffee"`,
`"Lowfat Soy Milk"`, `"Regular Soy Milk"`, `"Lowfat Chocolate Milk"`, `"Regular Chocolate Milk"`, `"Coke"`, `"Pepsi"`,
`"Sprite"`, `"Gatorade"`, `"Chardonnay"`, `"White Zinfandel"`, `"Merlot"`, `"Budweiser Beer"`, `"Coors Light Beer"`,
`"Clorox"`, `"Apple Juice"`, `"Cranberry Juice"`, `"Grape Juice"`, `"Ruby Grapefruit Juice"`, `"White Grapefruit Juice"`,
`"Shampoo"`, `"Strawberry Shampoo"`, `"Head & Shoulders Shampoo"`, `"Lemon Tea Powder"`, `"Orange Powder"`,
`"Pink Lemonade Powder"`, `"Cappuccino Powder"`, `"Salt Powder"`, `"Sugar Powder"`, `"Suisse Mocha Powder"`,
`"Pacific Ocean Surface Water"`.

## Differences of tinypbrt

tinypbrt reads the scene and does not open the files it refers to, so errors in images, meshes and other files are not found.

These scenes are right for pbrt-v4 (sometimes with a warning), but tinypbrt returns an error or a different value:

| pbrt-v4                                                                                                                             | tinypbrt                                                                   |
|-------------------------------------------------------------------------------------------------------------------------------------|----------------------------------------------------------------------------|
| `Option "disablepixeljitter" true`                                                                                                  | needs the type: `Option "bool disablepixeljitter" true`, exactly this name |
| `Option` after `WorldBegin`                                                                                                         | error                                                                      |
| names of color spaces in letters of any size (`"sRGB"`)                                                                             | only small letters (`"srgb"`)                                              |
| `"string lightsampler" "exhaustive"`, `"string wrap" "octahedralsphere"`, `"string filter" "EWA"`                                   | error (`"ewa"` is right)                                                   |
| `Integrator "function"`                                                                                                             | error                                                                      |
| `pixelsamples` 100 is 100 for `"sobol"` and `"paddedsobol"` and 64 for `"zsobol"`                                                   | 128, rounded up to a power of 2                                            |
| default `focaldistance` of `"perspective"` and `"orthographic"`: 1000000                                                            | 1e30                                                                       |
| default `pixelsamples` of `"independent"`: 4                                                                                        | 16                                                                         |
| `Lescale` of `"uniformgrid"` with a value for every cell                                                                            | only one value                                                             |
| `LightSource "goniometric"` without `filename`                                                                                      | error                                                                      |
| a texture of a texture which is an `"imagemap"` or `"ptex"` defined later                                                           | error                                                                      |
| `"hair"` with only `pheomelanin` has no `eumelanin`                                                                                 | `eumelanin` 1.3                                                            |
| unknown `splitmethod`, `lightsampler`, `mapping`, `filter`, `type` of a curve, `preset` and `ColorSpace`: a warning and the default | error                                                                      |
| `AttributeEnd` without `AttributeBegin`: ignored                                                                                    | error                                                                      |
| hexadecimal numbers of a `float` (`0x10`)                                                                                           | error                                                                      |
| names are compared after the normalization of UTF-8                                                                                 | byte by byte                                                               |

These scenes are errors in pbrt-v4, but tinypbrt reads them:

- types: `point`, `vector` and `normal3` are `point3`, `vector3` and `normal`; a `float` is a constant spectrum and a `string` is a
  name of a texture in the parameters with these types; parameters which are only a `float` in pbrt-v4 (`eta` and `g` of
  `"subsurface"`, `v00` of `"bilerp"`) can be textures;
- `rgb` reflectances larger than 1, wavelengths which do not increase;
- both of two parameters which exclude each other (`L` and `filename`, `Le` and `temperature`, `sigma_a` and `reflectance`);
- missing `lensfile`, `density`, `filename` of `"nanovdb"`, `sigma_a` and `sigma_s` of `"rgbgrid"`, only one of `sigma_a` and
  `sigma_s` of `"subsurface"`;
- `preset` of `"uniformgrid"`, `displacement` of `"hair"`, `"fastowen"` of `"halton"`, `"interface"` in `"mix"`, classes of textures
  which have only the other type (a `"spectrum"` `"fbm"`), 4 `dimension`s of `"checkerboard"`;
- a shutter which closes before it opens, a `"gbuffer"` in a `.png`, `"bdpt"` with another camera, moving area lights;
- `MakeNamedMedium "name" "homogeneous"` without `"string type"`.
