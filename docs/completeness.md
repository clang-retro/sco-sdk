# Completeness

Completeness: **57%** (222 of 386 reference names), measured on
2026-12-01 with the sysroot from the `main` branch.

## Reference API

The reference is the C interface that UnixWare and OpenServer give to
programs. The System V ABI (SVR4, Intel386 supplement) puts this interface
in libsys, libc and libm. The file [tools/svr4-api.txt](../tools/svr4-api.txt)
has the list of 386 names, in 15 areas. The list has only the names of
the interfaces. It has no text or files from SCO.

## Method

The script [tools/completeness.sh](../tools/completeness.sh) does the
count. For each name in the list, the script does these steps:

1. It links a static program with `ld.lld`. The program has `crt1.o`,
   `libc.a`, `libm.a` and `libclang_rt.builtins.a` from the sysroot,
   and an unresolved reference to the name.
2. It makes sure that the libraries define the name.

A name counts as "found" when the link is a success and the libraries
define the name. Thus, a name does not count when it needs a different
name that is not in the libraries. For example, `popen` needs `pipe`,
and `execl` needs `execve`.

The percentage for an area is the found names divided by the names in
that area. The total percentage is all found names divided by all 386
names. Each name has the same weight.

To do the count again, build the sysroot and run the script:

    LLD=<bin>/ld.lld ./tools/completeness.sh <sysroot> -v

The `-v` option also lists the names that are not found. The CI job
writes the same table to the summary of each run.

## Limits of the method

- The count looks at link results only. It does not make sure that a
  function operates correctly. The tests in [testing.md](testing.md) do
  that for some functions.
- Some found functions are simpler than on SCO. For example, `rename`
  is `link` and then `unlink`, and `signal` and `raise` operate only
  in the process. Refer to [programs.md](programs.md).
- The count does not include linking with the SCO shared libraries
  (`libc.so.1`). The SDK does not do this yet.
- The count does not include headers, libraries other than libc and
  libm (for example, libsocket and libnsl), or C++.

## Result per area

| Area                       | Found | Total |    % |
|----------------------------|------:|------:|-----:|
| System calls               |    21 |   102 |  20% |
| Process and signals        |    10 |    33 |  30% |
| Files and directories      |     4 |    23 |  17% |
| Terminal                   |     0 |    17 |   0% |
| IPC                        |     0 |    11 |   0% |
| Users and groups           |    10 |    11 |  90% |
| Standard I/O               |    39 |    41 |  95% |
| Strings and memory         |    25 |    25 | 100% |
| Conversion and characters  |    35 |    37 |  94% |
| Memory allocation          |     4 |     4 | 100% |
| Search and sort            |     9 |    11 |  81% |
| Time and locale            |    12 |    17 |  70% |
| Options and messages       |     2 |     3 |  66% |
| Random numbers             |    11 |    11 | 100% |
| Math                       |    40 |    40 | 100% |
| **All**                    |   222 |   386 |  57% |

## How to increase the percentage

Most of the names that are not found are system calls. The C library
(picolibc) has the code that uses them, but the SCO layer
(`libos/sco` in clang-retro/picolibc) does not have them yet. When the
layer gets a system call, the script finds it and the names that need it.
After a change, run the script again and update the percentage here and
in the README.
