# DOOM Import

With this project, you'll be able to export data from DOOM and DOOM II ``.wad`` files to the Wavefront ``.obj`` format, which can for example be used in rendering or opened in Blender.

## Dependencies

C++17 is required, as well as the autotools chain.
To build the executable, execute ``autoreconf --install``, followed by ``./configure`` and ``make``.
``autoreconf`` additionally has to know the macro ``AX_CXX_COMPILE_STDCXX``.
If there is an error message saying file '.in' not found, autoconf is likely stumbling on Windows-Style file endings (CRLF).
To fix this, you can use ``sed -i -e 's/\r$//' configure.ac`` and then re-try with ``autoreconf``.

Further, the following package is required:
```
sudo apt install libglm-dev
```

## Usage

TODO

Some of the maps (for example E1M1) are quite far away from the origin.
If you import the ``.obj`` files into Blender and can't find the model,
set your view distance to something high, like 10000, and keep zooming out.

## License

Copyright (C) 2025 Martin Meilinger<br>
License GPLv3+: GNU GPL version 3 or later <http://gnu.org/licenses/gpl.html><br>
This is free software: you are free to change and redistribute it.<br>
There is NO WARRANTY, to the extent permitted by law.
