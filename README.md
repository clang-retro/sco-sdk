# sco-sdk

[![built with clang-retro](https://clang-retro.github.io/assets/brand/badges/built-with.svg)](https://clang-retro.github.io/)
[![target: SCO UNIX](https://clang-retro.github.io/assets/brand/badges/sco.svg)](https://github.com/clang-retro/sco-sdk)

The SCO SDK lets you make programs for SCO UnixWare and OpenServer on
32-bit x86, with clang from
[clang-retro/llvm](https://github.com/clang-retro/llvm). It has a C
library, the C++ library, examples and tests. You do not need files
from SCO.

Completeness: 57% ([how we measure it](docs/completeness.md))

## Get started

- [Install the compiler and the SDK](docs/install.md). One command
  installs them on Linux. A Docker image is also available.
- [Start a CMake project](docs/cmake.md).
- [Build the sysroot yourself](docs/building.md).

## Documentation

- [All documentation and supported systems](docs/index.md)
- [C++](docs/cxx.md)
- [Running programs on Linux](docs/running.md)

## License

The SDK is under the Apache License v2.0 with LLVM Exceptions, the
license of the LLVM Project. Refer to [LICENSE](LICENSE) and [docs/license.md](docs/license.md).
