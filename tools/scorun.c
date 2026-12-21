/*
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 * Copyright (c) 2026 clang-retro contributors
 *
 * scorun: run a static 32-bit x86 SCO UnixWare or OpenServer program on
 * Linux, for testing.
 *
 *   scorun [-v] [-o] PROGRAM [ARGS...]
 *
 * Linux loads the program itself (a static SVR4 i386 ELF program has no
 * interpreter and nothing Linux refuses), and scorun follows it with
 * ptrace. SCO programs make system calls with lcall $7,$0, the number in
 * eax and the arguments on the stack above a return address. Linux has no
 * call gate there, so the lcall faults (SIGSEGV), and scorun puts the
 * Linux call that does the same work in the registers, an int $0x80 over
 * the lcall for one step, and then the lcall back. The kernel runs the
 * call in the program, so memory, files and brk are the program's own.
 * The result goes back the SVR4 way: in eax, with the carry flag set and
 * an SVR4 error number on failure, and the old struct stat converted.
 * Then the program goes on after the lcall.
 *
 * -o runs the program as OpenServer does: uname (utssys) gives "SCO_SV"
 * in place of "UNIX_SV", the calls that OpenServer numbers differently
 * (lstat, symlink, readlink, statfs, rename and the Xenix calls chsize,
 * ftime and nap) use its numbers, and the error numbers that differ
 * (ENOTEMPTY and ELOOP) are OpenServer's. -v prints each call. Only what the C
 * library in the sysroot uses is translated; any other call fails with
 * ENOSYS. Needs an x86-64 or i386 Linux host that runs 32-bit programs.
 */
#define _GNU_SOURCE
#include <errno.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/personality.h>
#include <sys/ptrace.h>
#include <sys/uio.h>
#include <sys/user.h>
#include <sys/wait.h>
#include <unistd.h>

#if defined(__x86_64__)
#define R_NR(r) ((r).orig_rax)
#define R_AX(r) ((r).rax)
#define R_BX(r) ((r).rbx)
#define R_CX(r) ((r).rcx)
#define R_DX(r) ((r).rdx)
#define R_SI(r) ((r).rsi)
#define R_DI(r) ((r).rdi)
#define R_BP(r) ((r).rbp)
#define R_SP(r) ((r).rsp)
#define R_FL(r) ((r).eflags)
#define R_IP(r) ((r).rip)
#elif defined(__i386__)
#define R_NR(r) ((r).orig_eax)
#define R_AX(r) ((r).eax)
#define R_BX(r) ((r).ebx)
#define R_CX(r) ((r).ecx)
#define R_DX(r) ((r).edx)
#define R_SI(r) ((r).esi)
#define R_DI(r) ((r).edi)
#define R_BP(r) ((r).ebp)
#define R_SP(r) ((r).esp)
#define R_FL(r) ((r).eflags)
#define R_IP(r) ((r).eip)
#else
#error "scorun needs an x86 Linux host"
#endif

/* Linux i386 system call numbers. */
enum {
    L_read = 3, L_write = 4, L_open = 5, L_close = 6, L_link = 9,
    L_unlink = 10, L_chdir = 12, L_time = 13, L_lseek = 19, L_getpid = 20,
    L_access = 33, L_kill = 37, L_mkdir = 39, L_rmdir = 40, L_brk = 45,
    L_ioctl = 54, L_stat64 = 195, L_fstat64 = 197, L_exit_group = 252,
    L_chmod = 15, L_utime = 30, L_fcntl = 55, L_getdents64 = 220,
    L_rename = 38, L_gettimeofday = 78, L_symlink = 83, L_readlink = 85,
    L_ftruncate = 93, L_fchmod = 94, L_poll = 168, L_lstat64 = 196,
    L_statfs64 = 268, L_fstatfs64 = 269, L_pause = 29,
};

/* The SVR4 numbers, which UnixWare and OpenServer share. */
enum {
    S_exit = 1, S_read = 3, S_write = 4, S_open = 5, S_close = 6,
    S_link = 9, S_unlink = 10, S_chdir = 12, S_time = 13, S_brk = 17,
    S_stat = 18, S_lseek = 19, S_getpid = 20, S_fstat = 28, S_access = 33,
    S_kill = 37, S_ioctl = 54, S_rmdir = 79, S_mkdir = 80,
    S_chmod = 15, S_utime = 30, S_fcntl = 62, S_getdents = 81,
    S_utssys = 57, S_poll = 87, S_pause = 29,
};

/* The calls that UnixWare (SVR4) and OpenServer (iBCS2, and the Xenix
 * calls: number << 8 | 40) number differently. */
enum {
    U_lstat = 88, U_symlink = 89, U_readlink = 90, U_fchmod = 93,
    U_statvfs = 103, U_fstatvfs = 104, U_rename = 134, U_gettimeofday = 156,
    O_statfs = 35, O_fstatfs = 38, O_symlink = 90, O_lstat = 91,
    O_readlink = 92, O_chsize = 0x0a28, O_ftime = 0x0b28, O_nap = 0x0c28,
    O_rename = 0x3028,
};

/* The SVR4 fcntl command that frees the space of a file from l_start. */
#define S_F_FREESP 11

enum { X_none, X_brk, X_stat, X_ioctl, X_dents, X_statvfs, X_statfs, X_ftime };

/* Linux struct statfs64 (i386, 84 bytes) at l to the SVR4 struct statvfs
 * of UnixWare (156 bytes) at b. */
static void statfs_to_statvfs(const unsigned char *l, unsigned char *b)
{
    uint32_t v[11];
    memset(b, 0, 156);
    v[0] = *(const uint32_t *)(l + 4);                 /* f_bsize */
    v[1] = *(const uint32_t *)(l + 60);                /* f_frsize */
    v[2] = (uint32_t)*(const uint64_t *)(l + 8);       /* f_blocks */
    v[3] = (uint32_t)*(const uint64_t *)(l + 16);      /* f_bfree */
    v[4] = (uint32_t)*(const uint64_t *)(l + 24);      /* f_bavail */
    v[5] = (uint32_t)*(const uint64_t *)(l + 32);      /* f_files */
    v[6] = (uint32_t)*(const uint64_t *)(l + 40);      /* f_ffree */
    v[7] = v[6];                                       /* f_favail */
    v[8] = *(const uint32_t *)(l + 48);                /* f_fsid */
    if (!v[1])
        v[1] = v[0];
    memcpy(b, v, 36);
    memcpy(b + 36, "scorun", 6);                       /* f_basetype */
    *(uint32_t *)(b + 56) = *(const uint32_t *)(l + 56); /* f_namemax */
}

/* Linux struct statfs64 at l to the System V struct statfs of OpenServer
 * (40 bytes: a short, then six longs, the name and the pack) at b. */
static void statfs_to_sysv(const unsigned char *l, unsigned char *b)
{
    uint32_t v[6];
    memset(b, 0, 40);
    v[0] = *(const uint32_t *)(l + 4);                 /* f_bsize */
    v[1] = *(const uint32_t *)(l + 60);                /* f_frsize */
    v[2] = (uint32_t)*(const uint64_t *)(l + 8);       /* f_blocks */
    v[3] = (uint32_t)*(const uint64_t *)(l + 16);      /* f_bfree */
    v[4] = (uint32_t)*(const uint64_t *)(l + 32);      /* f_files */
    v[5] = (uint32_t)*(const uint64_t *)(l + 40);      /* f_ffree */
    memcpy(b + 4, v, 24);
}

/* Linux directory entries (struct linux_dirent64), n bytes at l, to SVR4
 * ones (d_ino and d_off of 32 bits, d_reclen, d_name) at b. Returns the
 * size of the SVR4 entries, which is not more than n. */
static size_t dents_to_svr4(const unsigned char *l, size_t n, unsigned char *b)
{
    size_t out = 0;
    for (size_t o = 0; o + 19 < n;) {
        uint64_t ino, off;
        uint16_t lreclen, reclen;
        memcpy(&ino, l + o, 8);
        memcpy(&off, l + o + 8, 8);
        memcpy(&lreclen, l + o + 16, 2);
        if (lreclen < 20)
            break;
        const char *name = (const char *)l + o + 19;
        size_t      len = strnlen(name, lreclen - 19);
        uint32_t    ino32 = (uint32_t)ino, off32 = (uint32_t)off;
        reclen = (uint16_t)((10 + len + 1 + 3) & ~3u);
        memset(b + out, 0, reclen);
        memcpy(b + out, &ino32, 4);
        memcpy(b + out + 4, &off32, 4);
        memcpy(b + out + 8, &reclen, 2);
        memcpy(b + out + 10, name, len);
        out += reclen;
        o += lreclen;
    }
    return out;
}

static int   verbose, openserver;
static pid_t child;

static int rmem(uint32_t addr, void *buf, size_t n)
{
    struct iovec l = { buf, n }, r = { (void *)(uintptr_t)addr, n };
    return process_vm_readv(child, &l, 1, &r, 1, 0) == (ssize_t)n ? 0 : -1;
}

/* Writes go through ptrace, which also writes read-only pages (the lcall
 * in the program's text). */
static int wmem(uint32_t addr, const void *buf, size_t n)
{
    uint32_t start = addr & ~(uint32_t)(sizeof(long) - 1);
    for (uint32_t a = start; a < addr + n; a += sizeof(long)) {
        errno = 0;
        long w = ptrace(PTRACE_PEEKDATA, child, (void *)(uintptr_t)a, 0);
        if (errno)
            return -1;
        for (unsigned i = 0; i < sizeof(long); i++)
            if (a + i >= addr && a + i < addr + n)
                ((unsigned char *)&w)[i] = ((const unsigned char *)buf)[a + i - addr];
        if (ptrace(PTRACE_POKEDATA, child, (void *)(uintptr_t)a, (void *)w) < 0)
            return -1;
    }
    return 0;
}

/* Linux error numbers to SVR4 ones (UnixWare's), or OpenServer's. 1 to
 * 34 are the same. */
static uint32_t sco_errno(int e)
{
    switch (e) {
    case 35: return 45;                     /* EDEADLK */
    case 36: return 78;                     /* ENAMETOOLONG */
    case 37: return 46;                     /* ENOLCK */
    case 38: return 89;                     /* ENOSYS */
    case 39: return openserver ? 145 : 93;  /* ENOTEMPTY */
    case 40: return openserver ? 150 : 90;  /* ELOOP */
    case 75: return 79;                     /* EOVERFLOW */
    default: return e <= 34 ? (uint32_t)e : 22; /* else EINVAL */
    }
}

/* SVR4 open flags to Linux ones. */
static uint32_t open_flags(uint32_t f)
{
    uint32_t l = f & 3;               /* O_RDONLY, O_WRONLY, O_RDWR */
    if (f & 0x0084) l |= 04000;       /* O_NDELAY, O_NONBLOCK */
    if (f & 0x0008) l |= 02000;       /* O_APPEND */
    if (f & 0x0010) l |= 04010000;    /* O_SYNC */
    if (f & 0x0100) l |= 0100;        /* O_CREAT */
    if (f & 0x0200) l |= 01000;       /* O_TRUNC */
    if (f & 0x0400) l |= 0200;        /* O_EXCL */
    if (f & 0x0800) l |= 0400;        /* O_NOCTTY */
    return l;
}

/* SVR4 signal numbers to Linux ones, for kill. */
static uint32_t linux_sig(uint32_t s)
{
    static const unsigned char map[30] = {
        0, 1, 2, 3, 4, 5, 6, 0 /* EMT */, 8, 9, 7 /* BUS */, 11, 31 /* SYS */,
        13, 14, 15, 10 /* USR1 */, 12 /* USR2 */, 17 /* CHLD */, 30 /* PWR */,
        28 /* WINCH */, 23 /* URG */, 29 /* POLL */, 19 /* STOP */,
        20 /* TSTP */, 18 /* CONT */, 21 /* TTIN */, 22 /* TTOU */,
        26 /* VTALRM */, 27 /* PROF */,
    };
    return s < 30 ? map[s] : 0;
}

/* Linux struct stat64 (i386) to the old SVR4 struct stat (32 bytes). */
static void stat_to_sco(const unsigned char *l, unsigned char *b)
{
#define G32(o) (*(const uint32_t *)(l + (o)))
#define G64(o) (*(const uint64_t *)(l + (o)))
#define P16(o, v) (*(uint16_t *)(b + (o)) = (uint16_t)(v))
#define P32(o, v) (*(uint32_t *)(b + (o)) = (uint32_t)(v))
    memset(b, 0, 32);
    P16(0, G64(0));   /* st_dev */
    P16(2, G64(88));  /* st_ino */
    P16(4, G32(16));  /* st_mode */
    P16(6, G32(20));  /* st_nlink */
    P16(8, G32(24));  /* st_uid */
    P16(10, G32(28)); /* st_gid */
    P16(12, G64(32)); /* st_rdev */
    P32(16, G64(44)); /* st_size */
    P32(20, G32(64)); /* st_atime */
    P32(24, G32(72)); /* st_mtime */
    P32(28, G32(80)); /* st_ctime */
}

static const unsigned char lcall7[7] = { 0x9a, 0, 0, 0, 0, 7, 0 };

int main(int argc, char **argv)
{
    int a = 1;
    for (; a < argc && argv[a][0] == '-' && argv[a][1]; a++) {
        if (strcmp(argv[a], "-v") == 0)
            verbose = 1;
        else if (strcmp(argv[a], "-o") == 0)
            openserver = 1;
        else
            break;
    }
    if (a >= argc) {
        fprintf(stderr, "usage: scorun [-v] [-o] PROGRAM [ARGS...]\n");
        return 2;
    }

    child = fork();
    if (child < 0) {
        perror("fork");
        return 2;
    }
    if (child == 0) {
        /* No address randomization: the heap then starts right after the
         * bss, where an SVR4 kernel puts it, and brk() can grow it. */
        personality(ADDR_NO_RANDOMIZE);
        ptrace(PTRACE_TRACEME, 0, 0, 0);
        raise(SIGSTOP);
        execv(argv[a], argv + a);
        perror(argv[a]);
        _exit(127);
    }

    int st;
    waitpid(child, &st, 0);
    ptrace(PTRACE_SETOPTIONS, child, 0, (void *)(long)PTRACE_O_EXITKILL);

    int sig = 0;
    for (;;) {
        if (ptrace(PTRACE_CONT, child, 0, (void *)(long)sig) < 0)
            break;
        sig = 0;
        if (waitpid(child, &st, 0) < 0)
            break;
        if (WIFEXITED(st))
            return WEXITSTATUS(st);
        if (WIFSIGNALED(st)) {
            fprintf(stderr, "scorun: program killed by signal %d\n", WTERMSIG(st));
            return 128 + WTERMSIG(st);
        }
        if (!WIFSTOPPED(st))
            continue;
        if (WSTOPSIG(st) != SIGSEGV) {
            /* The SIGTRAP after execve is the debugger's, not the program's. */
            sig = WSTOPSIG(st) == SIGTRAP ? 0 : WSTOPSIG(st);
            continue;
        }

        struct user_regs_struct r, saved;
        ptrace(PTRACE_GETREGS, child, 0, &r);
        saved = r;
        uint32_t      ip = (uint32_t)R_IP(r), sp = (uint32_t)R_SP(r);
        unsigned char insn[7];
        if (rmem(ip, insn, 7) < 0 || memcmp(insn, lcall7, 7) != 0) {
            sig = SIGSEGV; /* a real fault */
            continue;
        }

        uint32_t snr = (uint32_t)R_AX(r), arg[4] = { 0 };
        rmem(sp + 4, arg, sizeof arg);
        long     nr = -1, handled = 1;
        int      extra = X_none;
        uint32_t la[3] = { arg[0], arg[1], arg[2] };
        uint32_t scratch = (sp - 512) & ~15u; /* below the program's stack */
        switch (snr) {
        case S_exit: nr = L_exit_group; break;
        case S_read: nr = L_read; break;
        case S_write: nr = L_write; break;
        case S_open: nr = L_open; la[1] = open_flags(arg[1]); break;
        case S_close: nr = L_close; break;
        case S_link: nr = L_link; break;
        case S_unlink: nr = L_unlink; break;
        case S_chdir: nr = L_chdir; break;
        case S_time: nr = L_time; la[0] = 0; break;
        case S_brk: nr = L_brk; extra = X_brk; break;
        case S_stat: nr = L_stat64; la[1] = scratch; extra = X_stat; break;
        case S_fstat: nr = L_fstat64; la[1] = scratch; extra = X_stat; break;
        case S_lseek: nr = L_lseek; break;
        case S_getpid: nr = L_getpid; break;
        case S_access: nr = L_access; break;
        case S_kill: nr = L_kill; la[1] = linux_sig(arg[1]); break;
        case S_ioctl:
            /* TCGETA, for isatty: Linux's TCGETS has the same number and a
             * bigger structure, so it goes into the scratch space. */
            if (arg[1] == 0x5401) {
                nr = L_ioctl; la[2] = scratch; extra = X_ioctl;
            }
            break;
        case S_rmdir: nr = L_rmdir; break;
        case S_mkdir: nr = L_mkdir; break;
        case S_chmod: nr = L_chmod; break;
        case S_utime: nr = L_utime; break;
        case S_fcntl:
            /* F_DUPFD, F_GETFD, F_SETFD, F_GETFL: the same numbers. */
            if (arg[1] <= 3) {
                nr = L_fcntl;
            } else if (arg[1] == S_F_FREESP) {
                /* struct flock: l_type, l_whence (shorts), l_start, l_len.
                 * Only "free from l_start to the end" (ftruncate). */
                int16_t  w[2];
                uint32_t start[2];
                if (rmem(arg[2], w, 4) == 0 && rmem(arg[2] + 4, start, 8) == 0
                    && w[1] == 0 && start[1] == 0) {
                    nr = L_ftruncate; la[1] = start[0];
                }
            }
            break;
        case S_getdents: nr = L_getdents64; extra = X_dents; break;
        case S_poll: nr = L_poll; break;
        case S_pause: nr = L_pause; break;
        case S_utssys:
            /* uname into the old struct utsname: five fields of 9 bytes. */
            if (arg[2] == 0) {
                static const char uw[45] = "UNIX_SV\0\0scorun\0\0\0"
                                           "4.2MP\0\0\0\0" "2.1.3\0\0\0\0"
                                           "i386\0\0\0\0";
                static const char os[45] = "SCO_SV\0\0\0scorun\0\0\0"
                                           "3.2\0\0\0\0\0\0" "5.0.7\0\0\0\0"
                                           "i386\0\0\0\0";
                handled = wmem(arg[0], openserver ? os : uw, 45) < 0 ? -14 : 0;
            }
            break;
        default:
            if (!openserver) {
                switch (snr) {
                case U_lstat: nr = L_lstat64; la[1] = scratch; extra = X_stat; break;
                case U_symlink: nr = L_symlink; break;
                case U_readlink: nr = L_readlink; break;
                case U_fchmod: nr = L_fchmod; break;
                case U_statvfs: nr = L_statfs64; la[1] = 84; la[2] = scratch; extra = X_statvfs; break;
                case U_fstatvfs: nr = L_fstatfs64; la[1] = 84; la[2] = scratch; extra = X_statvfs; break;
                case U_rename: nr = L_rename; break;
                case U_gettimeofday: nr = L_gettimeofday; la[1] = 0; break;
                }
            } else {
                switch (snr) {
                case O_lstat: nr = L_lstat64; la[1] = scratch; extra = X_stat; break;
                case O_symlink: nr = L_symlink; break;
                case O_readlink: nr = L_readlink; break;
                case O_statfs: nr = L_statfs64; la[1] = 84; la[2] = scratch; extra = X_statfs; break;
                case O_fstatfs: nr = L_fstatfs64; la[1] = 84; la[2] = scratch; extra = X_statfs; break;
                case O_rename: nr = L_rename; break;
                case O_chsize: nr = L_ftruncate; break;
                case O_ftime: nr = L_gettimeofday; la[0] = scratch; la[1] = 0; extra = X_ftime; break;
                case O_nap: nr = L_poll; la[0] = 0; la[1] = 0; la[2] = arg[0]; break;
                }
            }
            break;
        }

        long res;
        if (handled <= 0) {
            res = handled; /* done here, with no Linux call */
        } else if (nr < 0) {
            res = -38; /* ENOSYS */
        } else {
            /* int $0x80 over the lcall, for one step. */
            static const unsigned char int80[2] = { 0xcd, 0x80 };
            R_AX(r) = nr;
            R_BX(r) = la[0];
            R_CX(r) = la[1];
            R_DX(r) = la[2];
            R_NR(r) = -1;
            ptrace(PTRACE_SETREGS, child, 0, &r);
            wmem(ip, int80, 2);
            ptrace(PTRACE_SINGLESTEP, child, 0, 0);
            if (waitpid(child, &st, 0) < 0)
                break;
            if (WIFEXITED(st))
                return WEXITSTATUS(st);
            if (WIFSIGNALED(st))
                return 128 + WTERMSIG(st);
            wmem(ip, lcall7, 7);
            ptrace(PTRACE_GETREGS, child, 0, &r);
            res = (int32_t)(uint32_t)R_AX(r);
        }

        if (res >= 0) {
            if (extra == X_brk) {
                /* Linux returns the new break; SVR4's brk, 0 or failure. */
                res = (uint32_t)res >= arg[0] ? 0 : -12; /* ENOMEM */
            } else if (extra == X_stat) {
                unsigned char l[96], b[32];
                rmem(scratch, l, 96);
                stat_to_sco(l, b);
                wmem(arg[1], b, 32);
                res = 0;
            } else if (extra == X_ioctl) {
                res = 0;
            } else if (extra == X_statvfs || extra == X_statfs) {
                unsigned char l[84], b[156];
                rmem(scratch, l, 84);
                if (extra == X_statvfs)
                    statfs_to_statvfs(l, b);
                else
                    statfs_to_sysv(l, b);
                wmem(arg[1], b, extra == X_statvfs ? 156 : 40);
                res = 0;
            } else if (extra == X_ftime) {
                /* struct timeb: time, millitm, timezone, dstflag. */
                uint32_t tv[2];
                unsigned char tb[10] = { 0 };
                uint16_t ms;
                rmem(scratch, tv, 8);
                ms = (uint16_t)(tv[1] / 1000);
                memcpy(tb, &tv[0], 4);
                memcpy(tb + 4, &ms, 2);
                wmem(arg[0], tb, 10);
                res = 0;
            } else if (extra == X_dents && res > 0) {
                unsigned char *l = malloc((size_t)res), *b = malloc((size_t)res);
                if (l && b && rmem(arg[1], l, (size_t)res) == 0) {
                    size_t out = dents_to_svr4(l, (size_t)res, b);
                    wmem(arg[1], b, out);
                    res = (long)out;
                } else {
                    res = -12; /* ENOMEM */
                }
                free(l);
                free(b);
            }
        }
        if (verbose)
            fprintf(stderr, "scorun: call %u (%#x, %#x, %#x) = %ld\n", snr, arg[0],
                    arg[1], arg[2], res);

        r = saved;
        R_IP(r) = ip + 7;
        if (res < 0 && res > -4096) {
            R_AX(r) = sco_errno((int)-res);
            R_FL(r) |= 1;
        } else {
            R_AX(r) = (uint32_t)res;
            R_FL(r) &= ~1ul;
        }
        ptrace(PTRACE_SETREGS, child, 0, &r);
    }
    return 2;
}
