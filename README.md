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

## Quick start

    BIN=.../bin LLVM_SRC=llvm PICOLIBC_SRC=picolibc ./build-sysroot.sh <bin>/../i386-pc-sco
    clang --target=i386-pc-sco hello.c -o hello
    cc -o scorun tools/scorun.c && ./scorun ./hello

## Documentation

Refer to [docs/index.md](docs/index.md).

## License

The SDK is under the Apache License v2.0 with LLVM Exceptions, the
license of the LLVM Project.
Refer to [LICENSE](LICENSE) and [docs/license.md](docs/license.md).
