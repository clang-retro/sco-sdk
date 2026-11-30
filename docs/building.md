# Building the sysroot

Use these commands to build the sysroot, compile a program and run it:

    BIN=.../bin LLVM_SRC=llvm PICOLIBC_SRC=picolibc ./build-sysroot.sh <bin>/../i386-pc-sco
    clang --target=i386-pc-sco hello.c -o hello
    cc -o scorun tools/scorun.c && ./scorun ./hello

The variables are:

- `BIN`: the directory that has clang and the LLVM tools.
- `LLVM_SRC`: a checkout of clang-retro/llvm. The script uses it for
  compiler-rt.
- `PICOLIBC_SRC`: a checkout of clang-retro/picolibc.

By default, clang finds the sysroot in `<bin>/../i386-pc-sco`. If you put
the sysroot in a different directory, give it with `--sysroot`.

The C library is [picolibc](https://github.com/clang-retro/picolibc) with
its SCO layer (`libos/sco`). The layer makes the system calls directly.
Thus static programs do not need files from SCO. The repository and the
sysroot do not have files from SCO.
