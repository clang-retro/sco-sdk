# Running programs on Linux

`tools/scorun.c` builds with any Linux `cc` into a tool that runs a static
SCO program on an x86 Linux host that runs 32-bit programs. Linux loads
the program itself; scorun follows it with ptrace, and at each `lcall`
(which faults on Linux) makes the Linux call that does the same work in
the program and gives the result back the SCO way.

    scorun [-v] [-o] PROGRAM [ARGS...]

`-o` runs the program as OpenServer does: `uname` gives `SCO_SV` in place
of `UNIX_SV`, the calls that OpenServer numbers differently use its
numbers, and the error numbers are OpenServer's. `-v` prints each call.
Only the calls the sysroot's C library makes are translated.
