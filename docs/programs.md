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
  Most calls have the same number on UnixWare (SVR4.2) and OpenServer
  (SVR3.2 with iBCS2): `read`, `write`, `open`, `close`, `lseek`, the old
  `stat` and `fstat`, `brk`, `time`, `link`, `unlink`, `mkdir`, `rmdir`,
  `chdir`, `access`, `ioctl`, `getpid`, `kill`, `exit`, `chmod`, `pause`,
  `utime`, `fcntl`, `getdents`, `poll` and `utssys`.
- For the calls that the two systems number differently, the C library
  asks the kernel for its name (`uname`: `SCO_SV` or `UNIX_SV`) and then
  uses the numbers of that system:

  | Call | UnixWare | OpenServer |
  |---|---|---|
  | `lstat` | 88 | 91 |
  | `symlink` | 89 | 90 |
  | `readlink` | 90 | 92 |
  | `fchmod` | 93 | none (`ENOSYS`) |
  | `statvfs`, `fstatvfs` | 103, 104 | `statfs` 35, `fstatfs` 38 |
  | `rename` | 134 | Xenix 48 (`0x3028`) |
  | `gettimeofday` | 156 (microseconds) | Xenix `ftime` (`0x0b28`, milliseconds) |
  | `ftruncate` | `fcntl` `F_FREESP` | Xenix `chsize` (`0x0a28`) |
  | sleep | `poll` 87 | Xenix `nap` (`0x0c28`) |

  The numbers come from the SVR4 and iBCS2 call tables of FreeBSD's
  compatibility code (BSD license).
- Inode numbers, user and group IDs and device numbers are 16 bits (the
  old `struct stat`).
- Error numbers are read both ways: OpenServer numbers `ENOTEMPTY` and
  `ELOOP` differently from UnixWare (145 and 150 against 93 and 90).

Linking against SCO's own shared libraries (`libc.so.1`) isn't done yet.
