/// @file   config.h
/// @brief  irq2t application configuration

#pragma once

#define CONFIG_CLINT_BASE       0x02000000

#define UCLIC_LLEN              3
#define TRAP_IRQ_VECTOR_SIZE    256
#define TRAP_EXC_VECTOR_SIZE    16

#define IRQ2T_TIMER_M_ID        7
#define IRQ2T_TIMER_S_ID        5

#define IRQ2T_TM_INTERVAL       120u
#define IRQ2T_TS_INTERVAL       (IRQ2T_TM_INTERVAL + 1u)

#define IRQ2T_TRACE_SIZE        4096u
#define IRQ2T_TRACE_DUMP_PATH   "trace.log"

#define IRQ2T_CHAIN_LEVEL_LO    7u
#define IRQ2T_CHAIN_LEVEL_HI    6u
#define IRQ2T_VECT_LEVEL_SAME   2u
