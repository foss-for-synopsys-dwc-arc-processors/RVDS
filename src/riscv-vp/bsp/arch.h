/// @file       arch.h
/// @brief      RISC-V RV32 architecture specific register access

#pragma once

#include "arch_regs.h"

#define _csr_read(name, value) __asm__ __volatile__ ("csrr %0, " #name : "=r" (value) :: "memory")
#define __csr_read(name, value) _csr_read(name, value)

#define _csr_write(name, value) __asm__ __volatile__ ("csrw " #name ", %0" :: "r" (value)  : "memory")
#define __csr_write(name, value) _csr_write(name, value)

#define _csr_set(name, bit) __asm__ __volatile__ ("csrs " #name ", %0" :: "r" (bit) : "memory")
#define __csr_set(name, bit) _csr_set(name, BIT(bit))

#define _csr_clear(name, bit) __asm__ __volatile__ ("csrc " #name ", %0" :: "r" (bit) : "memory")
#define __csr_clear(name, bit) _csr_clear(name, BIT(bit))

#define _csr_set_mask(name, mask) __asm__ __volatile__ ("csrs " #name ", %0" :: "r" (mask) : "memory")
#define __csr_set_mask(name, mask) _csr_set_mask(name, mask)

#define _csr_clear_mask(name, mask) __asm__ __volatile__ ("csrc " #name ", %0" :: "r" (mask) : "memory")
#define __csr_clear_mask(name, mask) _csr_clear_mask(name, mask)

#define _csrrw_read(name, value) __asm__ __volatile__ ("csrrw %0, " #name ", x0": "=r" (value) :: "memory")
#define __csrrw_read(name, value) _csrrw_read(name, value)

#define _global_disable() __asm__ __volatile__ ("csrci mstatus, 8" ::: )
#define _global_enable()  __asm__ __volatile__ ("csrsi mstatus, 8" ::: )

#define ARG_UNUSED(x) (void)(x)
