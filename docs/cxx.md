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
- `<filesystem>`: directories, files, `directory_iterator`, `remove_all`,
  `rename` of files, `file_size`, hard links and permissions.
- `thread_local` variables. clang compiles them as emulated TLS
  (`__emutls_get_address` in picolibc), because SCO's kernels give no
  thread pointer.
- `std::chrono::steady_clock` and `system_clock`. Both have whole seconds,
  because the C library reads the time with the `time` call. The
  monotonic clock does not go back when the date is set back.
- `std::random_device`, which reads `/dev/urandom`.
- 64-bit atomic operations. The i386 has no instruction for them, thus
  picolibc does them as plain operations. This is safe because the
  program has one thread.

## Limits

- Threads: there is no `std::thread`, `std::mutex` or other thread
  support. The C library has no threads for SCO.
- `<filesystem>` cannot make or read symbolic links, change the size of a
  file, read the current directory or the free space of a file system.
  These operations fail with `ENOSYS` (`std::errc::function_not_supported`):
  UnixWare and OpenServer give these calls different numbers.
- Locales: only the `"C"` locale.
- Time zones: `std::chrono::tzdb` and `zoned_time` are not in the library.

## The test

`examples/cxx26test.cpp` checks the parts above. `tests/run-tests.sh`
builds it with `-O0` and `-O2` and runs it in scorun, with UnixWare's and
with OpenServer's error numbers. Set `CXXTEST=no` to skip it.
`build-sysroot.sh` builds the library with `tools/build-libcxx.sh`. Set
`CXXLIB=no` to build a sysroot without it.
