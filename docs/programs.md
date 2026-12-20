# What a program is

clang's SCO driver makes a static SVR4 ELF executable for the 80386,
linked with ld.lld at 0x8048000 (where SCO's linkers put programs), with
no interpreter and none of the GNU program headers the old kernels don't
know. Both systems load it:

- The code is for the i386 with x87 floating point, clang's default for
  `i386-pc-sco`. `-march=i486`, `-march=pentium` and so on work too, but
  leave SSE alone: UnixWare before 7.1.3 and OpenServer before 5.0.7 don't
  save SSE registers.
- System calls go through the `lcall $7,$0` gate, as with SCO's own libc.
  The layer uses only the calls UnixWare (SVR4.2) and OpenServer (SVR3.2
  with iBCS2) number the same: `read`, `write`, `open`, `close`, `lseek`,
  the old `stat` and `fstat`, `brk`, `time`, `link`, `unlink`, `mkdir`,
  `rmdir`, `chdir`, `access`, `ioctl`, `getpid`, `kill`, `exit`, `chmod`,
  `utime`, `fcntl` and `getdents`.
- So some things are simpler than on the systems themselves: `rename` is
  `link` and then `unlink` (not atomic, and not for directories), `lstat`
  is `stat`, the clock has whole seconds, and inode numbers, user and
  group IDs and device numbers are 16 bits (the old `struct stat`).
- Error numbers are read both ways: OpenServer numbers `ENOTEMPTY` and
  `ELOOP` differently from UnixWare (145 and 150 against 93 and 90).

Linking against SCO's own shared libraries (`libc.so.1`) isn't done yet.
