# C++

The sysroot has the C++ standard library of LLVM: libc++, libc++abi and
libunwind. You can compile C++26 programs (`-std=c++26`) and programs for
all of the earlier standards. Exceptions and RTTI operate.

    clang++ --target=i386-pc-sco -std=c++26 -O2 hello.cpp -o hello

Use `clang++` to link. It adds `-lc++` and `--eh-frame-hdr`. The linker
then makes the `.eh_frame_hdr` section and its `PT_GNU_EH_FRAME` program
header, which libunwind uses to find the unwind tables. A C program does
not get this program header.

## What you can use

- Exceptions, RTTI, coroutines, `<ranges>`, `<format>`, `<print>`,
  `<expected>`, `<mdspan>`, `<flat_map>`, iostreams.
- Threads: `std::thread`, `std::jthread`, mutexes, condition variables,
  futures, latches and barriers. The threads are in user mode, on one
  kernel thread, and the scheduler is cooperative: a thread runs until it
  waits, sleeps or yields. A kernel call that blocks (for example `read`)
  stops all threads.
- `thread_local` variables. clang compiles them as emulated TLS
  (`__emutls_get_address` in picolibc), because SCO's kernels give no
  thread pointer.
- `<filesystem>`: directories, files, `directory_iterator`, `remove_all`,
  `rename` (also of directories), `file_size`, `resize_file`, hard and
  symbolic links, permissions, `current_path`, `canonical` and `space`.
- `std::chrono::steady_clock` and `system_clock`, in microseconds on
  UnixWare and in milliseconds on OpenServer. The monotonic clock does
  not go back when the date is set back.
- The time zone database: `std::chrono::tzdb`, `locate_zone` and
  `zoned_time`. Compile with `-fexperimental-library`. Refer to
  [Time zones](#time-zones).
- The `"C.UTF-8"` locale, with UTF-8 conversions of wide characters.
- `std::random_device`, which reads `/dev/urandom`.
- 64-bit atomic operations. The i386 has no instruction for them, thus
  picolibc does them as plain operations. This is safe because only one
  thread runs at a time.

## UnixWare and OpenServer

The two systems give different numbers to some kernel calls (`lstat`,
`symlink`, `readlink`, `statvfs`, `rename`, `gettimeofday`, `ftruncate`
and sleep). At the first of these calls, the C library asks the kernel
for its name (`uname`): OpenServer gives `SCO_SV`, UnixWare `UNIX_SV`.
Then it uses the numbers of that system. One program thus operates on
both systems.

## Time zones

libc++ reads the IANA time zone database from the text file `tzdata.zi`.
The sysroot has it in `usr/share/zoneinfo`, with `leap-seconds.list`. The
tz data is in the public domain. SCO's own zoneinfo files are in the
compiled format, which libc++ does not read. Thus copy the two files to
the SCO system, into `/usr/share/zoneinfo` or into a directory that the
environment variable `TZDIR` names. `current_zone()` uses the name in
`TZ` (for example `EST5EDT` or `America/New_York`).

## Limits

- Threads are cooperative (refer to above). There is no parallel run on
  more than one processor.
- `fchmod` fails with `ENOSYS` on OpenServer, which has no such call.
  `std::filesystem::permissions` uses `chmod` and operates.
- Locales: only `"C"` and `"C.UTF-8"`.

## The test

`examples/cxx26test.cpp` checks the parts above. `tests/run-tests.sh`
builds it with `-O0` and `-O2` and `-fexperimental-library`, and runs it
in scorun as UnixWare and as OpenServer (`scorun -o`), with `TZDIR` set
to the sysroot's `usr/share/zoneinfo`. Set `CXXTEST=no` to skip it.
`build-sysroot.sh` builds the library with `tools/build-libcxx.sh`. Set
`CXXLIB=no` to build a sysroot without it.
