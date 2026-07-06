/// @file   trap.h
/// @brief  RISC-V trap configuration API

#pragma once

#include <stdint.h>
#include "config.h"
#include "uclic.h"

typedef struct trap_frame trap_frame_t;

typedef void __attribute__((interrupt)) (*vectored_handler_t)(void);
typedef void (*direct_handler_t)(trap_frame_t *frame);
typedef void (*chain_handler_t)(trap_frame_t *frame);

typedef struct {
    void              *handler;
    uclic_sourcecfg_t  opts;
} trap_cfg_t;

typedef uint32_t nested_vectored_csr_t[2];

#define DIRECT_TRAP_HANDLER            __attribute__((noinline))
#define VECTORED_TRAP_HANDLER          __attribute__((interrupt))
#define NESTED_VECTORED_TRAP_HANDLER   __attribute__((interrupt))
#define EXCEPTION_TRAP_HANDLER         __attribute__((interrupt))
#define CHAINED_TRAP_HANDLER           __attribute__((noinline))

#define NESTED_VECTORED_PROLOGUE(_nest) do {                            \
    uintptr_t r1;                                                       \
    __asm__ volatile (                                                  \
        "csrr  %0, mepc\n"                                              \
        "sw    %0, %1\n"                                                \
        "csrr  %0, mstatus\n"                                           \
        "sw    %0, %2\n"                                                \
        "li    %0, 0x400\n"                                             \
        "csrc  mstatush, %0\n"                                          \
        "csrsi mstatus, 8\n"                                            \
        : "=&r" (r1)                                                    \
        : "m" ((_nest)[0]), "m" ((_nest)[1])                            \
        : "memory");                                                    \
} while (0)

#define NESTED_VECTORED_EPILOGUE(_nest) do {                            \
    uintptr_t r1;                                                       \
    __asm__ volatile (                                                  \
        "li    %0, 0x400\n"                                             \
        "csrs  mstatush, %0\n"                                          \
        "li    %0, 0x40004000\n"                                        \
        "lw    zero, 0x10(%0)\n"                                        \
        "lw    %0, %1\n"                                                \
        "csrw  mepc, %0\n"                                              \
        "lw    %0, %2\n"                                                \
        "csrw  mstatus, %0\n"                                           \
        : "=&r" (r1)                                                    \
        : "m" ((_nest)[0]), "m" ((_nest)[1])                            \
        : "memory");                                                    \
} while (0)

void trap_init(unsigned mode);

void trap_exc_setvec(unsigned code, void *fn);
void trap_exc_config(unsigned code, const trap_cfg_t *cfg);

void trap_maj_setvec(unsigned id, void *fn);
void trap_maj_setie(unsigned id);
void trap_maj_clrie(unsigned id);
void trap_maj_setip(unsigned id);
void trap_maj_clrip(unsigned id);
void trap_maj_config(unsigned id, const trap_cfg_t *cfg);

void trap_ext_setvec(unsigned iid, void *fn);
void trap_ext_set_trigger(unsigned iid, trig_mode_t mode);
void trap_ext_set_priority(unsigned iid, unsigned priority);
void trap_ext_set_priority_ex(unsigned iid, unsigned level, unsigned priority);
void trap_ext_setie(unsigned iid);
void trap_ext_clrie(unsigned iid);
void trap_ext_setip(unsigned iid);
void trap_ext_clrip(unsigned iid);
void trap_ext_delivery(unsigned enable);
void trap_ext_threshold(uint32_t threshold);
void trap_ext_config(unsigned iid, const trap_cfg_t *cfg);

void trap_chain_setvec(unsigned iid, chain_handler_t handler);
void trap_chain_set_priority(unsigned iid, unsigned priority);
void trap_chain_config(unsigned iid, const trap_cfg_t *cfg);
void trap_chain_set_trigger(unsigned iid, trig_mode_t mode);
void trap_chain_setie(unsigned iid);
void trap_chain_clrie(unsigned iid);
void trap_chain_setip(unsigned iid);
void trap_chain_clrip(unsigned iid);
