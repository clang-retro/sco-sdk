# sco-sdk

[![built with clang-retro](https://clang-retro.github.io/assets/brand/badges/built-with.svg)](https://clang-retro.github.io/)
[![target: SCO UNIX](https://clang-retro.github.io/assets/brand/badges/sco.svg)](https://github.com/clang-retro/sco-sdk)

The SCO SDK has a sysroot, examples and tests for SCO UnixWare and
OpenServer on 32-bit x86. Use it with clang from
[clang-retro/llvm](https://github.com/clang-retro/llvm) and its
`i386-pc-sco` target. You do not need files from SCO.

Completeness: 57% ([how we measure it](docs/completeness.md))

| System | Releases | State |
|---|---|---|
| SCO UnixWare | 2.x, 7.x (and Caldera OpenUNIX 8) | static programs work, tested in scorun |
| SCO OpenServer | 5.0.x, 6.0 | static programs work, tested in scorun |

No program has operated on a real UnixWare or OpenServer system yet.

The sysroot has the C++ library of LLVM (libc++): C++26 with exceptions,
RTTI, threads, `<filesystem>` and time zones. Refer to [C++](docs/cxx.md).

## Quick start

Install the compiler and the SCO sysroot with one command
(Linux x86_64):

```sh
curl -fsSL https://clang-retro.github.io/install.sh | sh -s -- sco
export PATH="$HOME/.local/opt/clang-retro/bin:$PATH"
clang --config=sco.cfg -O2 hello.c -o hello
```

Or use the Docker image (any host that runs Docker):

```sh
docker run --rm -v "$PWD:/src" ghcr.io/clang-retro/sco clang -O2 hello.c -o hello
```

Refer to [Installing](docs/install.md) for all of the options, and to
[Building](docs/building.md) to build the sysroot yourself.

To start a CMake project, use the [CMake template](https://github.com/clang-retro/cmake-template):

```sh
cmake -B build -DCLANG_RETRO_TARGET=sco
cmake --build build
```

Refer to [Start a CMake project](docs/cmake.md).

## Documentation

Refer to [docs/index.md](docs/index.md) and
[Installing](docs/install.md).

## License

The SDK is under the Apache License v2.0 with LLVM Exceptions, the
license of the LLVM Project.
Refer to [LICENSE](LICENSE) and [docs/license.md](docs/license.md).
