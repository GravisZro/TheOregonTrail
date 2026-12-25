# Tests

The CMake test suite compiles the original Pascal library C sources directly.

## CTest tests

- `ufont_unit_tests` — `ufont_test.c` plus the stub headers in
  `ufont_stub/`; exercises the font/raster helpers from
  `../pascal/v2.0/pcx_text/ufont.c`.
- `bgi_unit_tests` — `bgi_test.c`; exercises the BGI-compatible graphics
  helpers from `../pascal/v2.0/bgi/bgi.c`.

Build and run:

```sh
cmake --build build --target tests
cd build && ctest --output-on-failure
```

The test executables are built with `-m32` and are excluded from the default
build.

## Win32 window demos

`win32_window_demo.c` and `win32_window_demo.cpp` are minimal manual Win32
window programs used to check the cross-compiler/runtime setup.  They are not
part of CTest.  Their build commands are documented at the top of each file.
