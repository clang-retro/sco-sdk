# Tests

    CC=$BIN/clang SYSROOT=sysroot tests/run-tests.sh tests-out

builds `examples/abitest.c` (calls, struct return, 64-bit, 128-bit and
floating point arithmetic, varargs, setjmp, static constructors, malloc,
files, directories, errors, the command line and time) at `-O0`, `-O2`
and `-Os` and for three CPUs, and `examples/hello.c`, and runs them in
scorun with both sets of error numbers. It also checks the program
headers. The CI does the same with clang from clang-retro/llvm's
`llvm-prebuilt` release.
