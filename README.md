# DOOM Import

With this program, you are able to export the map geometry from DOOM and DOOM II ``.WAD`` files to the Wavefront ``.obj`` format,
which can for example be used in rendering or opened in Blender.
Both the 2D top-down view and 3D geometry will be created.
The wall, floor and ceiling textures will be extracted as ``.png`` files.
By referencing these textures through an ``.mtl`` file, the 3D geometry will be textured.
Sprites, enemies and further elements are not extracted by this program.

## Dependencies

C++17 is required, as well as the autotools chain.
To build the executable, execute
```
autoreconf --install
```
followed by
```
./configure
```
and
```
make
```
``autoreconf`` additionally has to know the macro ``AX_CXX_COMPILE_STDCXX``.

If there is an error message saying file ``.in`` not found, autoconf is likely stumbling on Windows-Style file endings (CRLF).
To fix this, you can use
```
sed -i -e 's/\r$//' configure.ac
```
and then re-try with
```
autoreconf
```

Further, the following packages are required:
```
sudo apt install libglm-dev libpng++-dev
```

## Usage

### Basic Usage

After building the executable (see above),
you can run the program without options
```
./doom_import
```
to extract the geometry and textures of the original DOOM game
from the included ``.WAD`` file ``wad_files/DOOM.WAD`` and export it into
``.obj``, ``.mtl`` and ``.png`` files (as appropriate) in a sub-folder of ``out/``.
For extracting geometry and texture data from other DOOM ``.WAD`` files, use ``--wad-file (file)`` (or ``-w (file)`` for short).
For further available options, see via the ``--help`` option.

Three ``.WAD`` files are included in the ``wad_files/`` folder, containing the data for:
the first DOOM (``DOOM.WAD``),
the shareware version of the first DOOM (``DOOM1.WAD``), which only contains the first episode,
and DOOM II (``DOOM2.WAD``).

### Importing in Blender

The ``.obj`` files can be imported in Blender via 'File' -> 'Import' -> 'Wavefront (.obj)'.
The positive Y axis is forward and the positive Z axis is up.

To properly display the textures,
set the Viewport Shading to 'Solid'
(the second, filled-in, sphere on the top right)
and in the Shading Options
(the down arrow next to said spheres)
set Lighting to 'Flat' and Color to 'Texture',
and also enable Backface Culling.

### Usage Details

With every run of this program, a new folder is created in ``out/``.
In this new folder, the generated files are further organized in the sub-folders ``maps/`` and ``textures/``.
``maps/`` contains all the geometrical data for the different maps, separated into ``2D/`` and ``3D/``.
``textures/`` contains all extracted textures, as the name already suggests.
They are subdivided into the floor and ceiling textures (``flats/``),
the bits and pieces that make up the wall textures (``patches/``),
and the actual wall textures in their assembled form (``assembled_textures/``).

Two command line arguments are used for controlling how the textures are generated:

``--palette (palette_num)`` (or ``-p (palette_num)`` for short) specifies which of DOOM's color palettes should be used.
Default is to use the "base" palette 0.
For details on these palettes, see the next section.

When ``--use-light-levels`` (or ``-l``) is set, the textures will use the light level of the respective sector
instead of always using full brightness.
However, this way a lot more textures need to be generated (one variant for each light level),
which will make the program noticeably slower.

Note: Depending on your system, running this program takes a moment, especially when using the ``-l`` option.

### Summary of DOOM's PLAYPAL Color Palettes

DOOM has a total of 14 color palettes (IDs 0 to 13),
which are used based on actions in-game.
Palette 0 is the 'normal' palette.

Palettes 1 to 8 are increasingly red.
They are used when the player gets hurt.
The more damage the player takes in a short amount of time, the more red everything becomes.

Palettes 9 to 12 are increasingly yellow.
They are used briefly when picking up items.

Palette 13 has a green tint and is used while wearing the radiation suit.

Due to a bug in the DOOM code, palettes 1 and 9 are actually never used.
For further details see the [DOOM wiki](https://doomwiki.org/wiki/PLAYPAL).

### Additional Notes

The original ``.WAD`` files from DOOM 1 and 2 contain bugged geometry.
Therefore, this program filters out these errors and replaces them with corrected geometry.
(I can't guarantee that I found all of them, though.)
This behavior can be suppressed by using the ``--no-buggy-linedef-replacement`` (or ``-n``) option.
However be warned: Using this option with any of the included ``.WAD`` files will crash!
The intention of this option is to allow the theoretical usage of other ``.WAD`` files
than the ones included here.
At the same time, I neither tested nor support using different ``.WAD`` files
other than the ones included in this project.
If you try it and it works: great.
If it doesn't work, it's your problem.

Since DOOM defines some of the maps quite far away from the origin,
this program shifts them so that the center of their AABB lies close to the origin.
If this is unwanted, it can be disabled with ``--no-move-to-origin``.

This program automatically generates the Backface geometry of the maps.
If your application doesn't support or doesn't use Backface Culling,
the generation of Backfaces can be switched off with ``--no-backfaces``.

## License

Copyright (C) 2026 Martin Meilinger<br>
License GPLv3+: GNU GPL version 3 or later <http://gnu.org/licenses/gpl.html><br>
This is free software: you are free to change and redistribute it.<br>
There is NO WARRANTY, to the extent permitted by law.
