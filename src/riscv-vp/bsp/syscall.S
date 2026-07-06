### @file   syscall.S
### @brief  RISC-V Virtual Platform - semihosting and syscall interface

### Triggers a syscall via TLM at SYSCALL_ADDR by writing (hart_id, 0).
### hart_id is hardcoded to 0 (single core config).

.equ SYSCALL_ADDR, 0x02010000


### ---------------------------------------------------------------------------
### Generic syscall trigger
### ---------------------------------------------------------------------------

.globl _semihost_syscall

# int _semihost_syscall(int syscall_num, int a0, int a1, int a2, int a3)
# syscall_num in a0, a0 in a1, a1 in a2, a2 in a3, a3 in t0
_semihost_syscall:
	addi	sp, sp, -32
	sw	a0, 28(sp)		# syscall_num
	sw	a1, 24(sp)		# a0 (buf/fd)
	sw	a2, 20(sp)		# a1 (count/flags)
	sw	a3, 16(sp)		# a2 (mode/offset)
	sw	t0, 12(sp)		# a3
	sw	a7, 8(sp)
	sw	t1, 4(sp)

	lw	a7, 28(sp)		# syscall_num
	lw	a0, 24(sp)		# a0
	lw	a1, 20(sp)		# a1
	lw	a2, 16(sp)		# a2
	lw	a3, 12(sp)		# a3

	li	t0, SYSCALL_ADDR
	li	t1, 0
	sw	t1, 0(t0)

	lw	t1, 4(sp)
	lw	a7, 8(sp)
	addi	sp, sp, 32
	ret


### ---------------------------------------------------------------------------
### File operations
### ---------------------------------------------------------------------------

.globl _semihost_open

# int _semihost_open(const char *pathname, int flags, int mode)
_semihost_open:
	addi	sp, sp, -32
	sw	a0, 28(sp)
	sw	a1, 24(sp)
	sw	a2, 20(sp)
	sw	a7, 16(sp)
	sw	t0, 12(sp)
	sw	t1, 8(sp)

	lw	a0, 28(sp)		# pathname
	lw	a1, 24(sp)		# flags
	lw	a2, 20(sp)		# mode
	li	a7, 1024			# SYS_open

	li	t0, SYSCALL_ADDR
	li	t1, 0
	sw	t1, 0(t0)

	lw	t1, 8(sp)
	lw	a7, 16(sp)
	lw	t0, 12(sp)
	addi	sp, sp, 32
	ret


.globl _semihost_close

# int _semihost_close(int fd)
_semihost_close:
	addi	sp, sp, -16
	sw	a0, 12(sp)
	sw	a7, 8(sp)
	sw	t0, 4(sp)

	mv	a0, a1			# fd
	li	a7, 57			# SYS_close

	li	t0, SYSCALL_ADDR
	li	a3, 0
	sw	a3, 0(t0)

	lw	a3, 4(sp)
	lw	a7, 8(sp)
	lw	a0, 12(sp)
	addi	sp, sp, 16
	ret


.globl _semihost_read

# int _semihost_read(int fd, void *buf, int count)
_semihost_read:
	addi	sp, sp, -32
	sw	a0, 28(sp)
	sw	a1, 24(sp)
	sw	a2, 20(sp)
	sw	a7, 16(sp)
	sw	t0, 12(sp)
	sw	t1, 8(sp)

	lw	a0, 28(sp)		# fd
	lw	a1, 24(sp)		# buf
	lw	a2, 20(sp)		# count
	li	a7, 63			# SYS_read

	li	t0, SYSCALL_ADDR
	li	t1, 0
	sw	t1, 0(t0)

	lw	t1, 8(sp)
	lw	a7, 16(sp)
	lw	t0, 12(sp)
	addi	sp, sp, 32
	ret


.globl _semihost_write

# int _semihost_write(int fd, const void *buf, int count)
_semihost_write:
	addi	sp, sp, -32
	sw	a0, 28(sp)
	sw	a1, 24(sp)
	sw	a2, 20(sp)
	sw	a7, 16(sp)
	sw	t0, 12(sp)
	sw	t1, 8(sp)

	lw	a0, 28(sp)		# fd
	lw	a1, 24(sp)		# buf
	lw	a2, 20(sp)		# count
	li	a7, 64			# SYS_write

	li	t0, SYSCALL_ADDR
	li	t1, 0
	sw	t1, 0(t0)

	lw	t1, 8(sp)
	lw	a7, 16(sp)
	lw	t0, 12(sp)
	addi	sp, sp, 32
	ret


.globl _semihost_lseek

# int _semihost_lseek(int fd, int offset, int whence)
_semihost_lseek:
	addi	sp, sp, -20
	sw	a0, 16(sp)
	sw	a1, 12(sp)
	sw	a2, 8(sp)
	sw	a7, 4(sp)
	sw	t0, 0(sp)

	lw	a0, 16(sp)		# fd
	lw	a1, 12(sp)		# offset
	lw	a2, 8(sp)			# whence
	li	a7, 62			# SYS_lseek

	li	t0, SYSCALL_ADDR
	li	a3, 0
	sw	a3, 0(t0)

	lw	a3, 0(sp)
	lw	a7, 4(sp)
	addi	sp, sp, 20
	ret


.globl _semihost_brk

# void *_semihost_brk(void *addr)  (returns current heap when addr=0)
_semihost_brk:
	addi	sp, sp, -16
	sw	a0, 12(sp)
	sw	a7, 8(sp)
	sw	t0, 4(sp)

	mv	a0, a1			# addr
	li	a7, 214			# SYS_brk

	li	t0, SYSCALL_ADDR
	li	a3, 0
	sw	a3, 0(t0)

	lw	a3, 4(sp)
	lw	a7, 8(sp)
	lw	a0, 12(sp)
	addi	sp, sp, 16
	ret


### ---------------------------------------------------------------------------
### Console / I/O helpers
### ---------------------------------------------------------------------------

.globl _semihost_writec

# int _semihost_writec(int arg)
# Write single character to host's console
# arg is in a0
_semihost_writec:
	addi sp, sp, -8
	sw   a7, 4(sp)
	li   a7, 5				# syscall_id = 5;
	li   t0, SYSCALL_ADDR
	# FIXME: fake mhartid by hardcoding it to 0
	mv   t1, zero
	sw   t1, 0(t0)
	lw   a7, 4(sp)
	addi sp, sp, 8

	ret


.globl _semihost_write_stdout

# int _semihost_write_stdout(const void *buf, int count)
# Write count bytes from buf to stdout via SYS_write (syscall 64)
# caller: a0=buf, a1=count
# syscall: a0=fd(1), a1=buf, a2=count, a7=64
_semihost_write_stdout:
	addi	sp, sp, -32
	sw	a0, 28(sp)		# save caller's buf (a0)
	sw	a1, 24(sp)		# save caller's count (a1)
	sw	a7, 20(sp)
	sw	t0, 16(sp)
	sw	t1, 12(sp)

	li	a0, 1			# fd = 1 (stdout)
	lw	a1, 28(sp)		# buf
	lw	a2, 24(sp)		# count
	li	a7, 64			# syscall_id = SYS_write

	li	t0, SYSCALL_ADDR
	mv	t1, zero
	sw	t1, 0(t0)

	lw	t1, 12(sp)
	lw	t0, 16(sp)
	lw	a7, 20(sp)
	addi	sp, sp, 32

	ret


### ---------------------------------------------------------------------------
### Host-specific test helpers
### ---------------------------------------------------------------------------

.globl _semihost_host_error

# void _semihost_host_error(void)
# SYS_host_error (1) - throws runtime_error
_semihost_host_error:
	addi	sp, sp, -8
	sw	a7, 4(sp)
	li	a7, 1			# SYS_host_error
	li	t0, SYSCALL_ADDR
	li	t1, 0
	sw	t1, 0(t0)
	lw	a7, 4(sp)
	addi	sp, sp, 8
	ret


.globl _semihost_host_test_pass

# void _semihost_host_test_pass(void)
# SYS_host_test_pass (2) - prints TEST_PASS (green)
_semihost_host_test_pass:
	addi	sp, sp, -8
	sw	a7, 4(sp)
	li	a7, 2			# SYS_host_test_pass
	li	t0, SYSCALL_ADDR
	li	t1, 0
	sw	t1, 0(t0)
	lw	a7, 4(sp)
	addi	sp, sp, 8
	ret


.globl _semihost_host_test_fail

# void _semihost_host_test_fail(int testnum)
# SYS_host_test_fail (3) - prints TEST_FAIL (red) with testnum
_semihost_host_test_fail:
	addi	sp, sp, -16
	sw	a0, 12(sp)
	sw	a7, 8(sp)
	li	a7, 3			# SYS_host_test_fail
	lw	a0, 12(sp)		# testnum
	li	t0, SYSCALL_ADDR
	li	t1, 0
	sw	t1, 0(t0)
	lw	a7, 8(sp)
	addi	sp, sp, 16
	ret


### ---------------------------------------------------------------------------
### Halt / exit
### ---------------------------------------------------------------------------

.globl _semihost_halt

# void _semihost_halt(int arg1, int arg2)
# Stop simulation of the test with number in arg1 (a0) with result in arg2 (a1)
_semihost_halt:
	addi sp, sp, -8
	sw   a7, 4(sp)
	li   a7, 2				# syscall_id = 2 (pass);
	beq  a1, zero, 1f
	li   a7, 3				# syscall_id = 3 (fail)
1:
	li   t0, SYSCALL_ADDR

	# getting hart_id could be a problem, due to lack of permissions
	# to access mhartid M-level CSR; need to replace it with sys_call()

	# csrr t1, mhartid
	li   t1, 0		# hart_id = 0; will work for single core config only

	sw   t1, 0(t0)
	lw   a7, 4(sp)
	addi sp, sp, 8

	ret
