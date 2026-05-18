/**
** @file   uclic.h
** @brief  RISC-V Unified Interrupt Architecture - uCLIC Driver Header
**
** @author  Alexey Khomich <reosdev@gmail.com>
**
**          Copyright (c) 2025-2026 Synopsys Inc.
**          SPDX-License-Identifier: Apache-2.0
**/

#pragma once

/*
** UIA uCLIC Delevery Modes
*/

typedef enum _uclic_delivery_en {
    UCLIC_MODE_DIR         = 0,   // LEGACY (secondary) + DIRECT
    UCLIC_MODE_VEC         = 1,   // LEGACY (secondary) + VECTORED
    UCLIC_MODE_NEST_DIR    = 2,   // NESTED (primary)   + DIRECT
    UCLIC_MODE_NEST_VEC    = 3,   // NESTED (primary)   + VECTORED
} uclic_delivery_t;

/*
** UIA uCLIC Interrupt Source Configuration Definitions
*/

#define UCLIC_ENABLED                       (0x80000000)
#define UCLIC_PRIO(__level__, __iprio__)    ((__level__<<20)|(__iprio__ << 16))
#define UCLIC_TRIG_DETACHED                 (0x01)
#define UCLIC_TRIG_EDGE_POS                 (0x01)
#define UCLIC_TRIG_EDGE_NEG                 (0x01)
#define UCLIC_TRIG_LEVEL_HI                 (0x01)
#define UCLIC_TRIG_LEVEL_LO                 (0x01)

/*
** UIA uCLIC API
*/

extern void exc_default_handler(void);
extern void irq_default_handler(void);

extern int uclic_config(int mode, int llen, void *tvec);
extern int uclic_enable(int enable);
extern int uclic_threshold(int ithreshold);

extern int uclic_irq_config(int id, int sourcecfg);
extern int uclic_irq_enable(int id, int enable);
extern int uclic_irq_inject(int id);

/*
** UIA uCLIC Helpers
*/

#define m_irq_disable()                 __csrc(CSR_MSTATUS, 1 << 3)
#define m_irq_enable()                  __csrs(CSR_MSTATUS, 1 << 3)
#define msi_send(__msg__)               __meid_base[UCLIC_SETIPNUM] = __msg__

#define ecall(__fid__, __args__)  {                                     \
    register unsigned long a0 asm ("a0") = (unsigned long)(__fid__);    \
    register unsigned long a1 asm ("a1") = (unsigned long)(__args__);   \
    asm volatile ( "ecall \n" : "+r"(a0), "+r"(a1) : : "memory" );      \
}
