# DOOM Import

With this project, you'll be able to export map geometry from DOOM and DOOM II ``.WAD`` files to the Wavefront ``.obj`` format,
which can for example be used in rendering or opened in Blender.

## Dependencies

C++17 is required, as well as the autotools chain.
To build the executable, execute ``autoreconf --install``, followed by ``./configure`` and ``make``.
``autoreconf`` additionally has to know the macro ``AX_CXX_COMPILE_STDCXX``.
If there is an error message saying file '.in' not found, autoconf is likely stumbling on Windows-Style file endings (CRLF).
To fix this, you can use ``sed -i -e 's/\r$//' configure.ac`` and then re-try with ``autoreconf``.

Further, the following packages are required:
```
sudo apt install libglm-dev libpng++-dev
```

## Usage

After building the executable (see above),
you can run the program without options (``./doom_import``) to extract the geometry of the original DOOM game
from the included ``.WAD`` file ``wad_files/DOOM.WAD`` and export it into ``.obj`` files in the sub-folders of ``out/``.
For extracting geometry data from other DOOM ``.WAD`` files, use ``--wad-file (file)`` (or ``-w (file)`` for short).
For further available options, see via the ``--help`` option.

Three ``.WAD`` files are included in the ``wad_files/`` folder, containing the data for:
the original DOOM (``DOOM.WAD``),
the shareware version of the original DOOM (``DOOM1.WAD``), which only contains the first episode,
and DOOM II (``DOOM2.WAD``).

Some of the maps (for example E1M1) are quite far away from the origin.
If you import the ``.obj`` files into Blender and can't find the model,
set your view distance to something high, like 100000, and keep zooming out
(and looking around).

The positive Y axis is forward and the positive Z axis is up.

## License

Copyright (C) 2025 Martin Meilinger<br>
License GPLv3+: GNU GPL version 3 or later <http://gnu.org/licenses/gpl.html><br>
This is free software: you are free to change and redistribute it.<br>
There is NO WARRANTY, to the extent permitted by law.
