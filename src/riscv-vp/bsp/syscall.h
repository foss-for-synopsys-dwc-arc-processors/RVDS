/// @file   syscall.h
/// @brief  RISC-V Virtual Platform - semihosting and syscall interface

#pragma once

#include <stddef.h>

// Generic syscall trigger
extern int _semihost_syscall(int syscall_num, int a0, int a1, int a2, int a3);

// File operations
extern int _semihost_open(const char *pathname, int flags, int mode);
extern int _semihost_close(int fd);
extern int _semihost_read(int fd, void *buf, int count);
extern int _semihost_write(int fd, const void *buf, int count);
extern int _semihost_lseek(int fd, int offset, int whence);
extern void *_semihost_brk(void *addr);

// Console / I/O helpers
extern int _semihost_writec(int arg);
extern int _semihost_write_stdout(const void *buf, int count);

// Host-specific test helpers
extern void _semihost_host_error(void);
extern void _semihost_host_test_pass(void);
extern void _semihost_host_test_fail(int testnum);

// Halt / exit
extern int __attribute__((noreturn)) _semihost_halt(int arg1, int arg2);
#define exit(__status__)    _semihost_halt(0, __status__)

// Standard write() wrapper: delegates to _semihost_write (supports any fd)
static inline int write(int fd, const void *buf, size_t count)
{
	return _semihost_write(fd, buf, (int)count);
}
