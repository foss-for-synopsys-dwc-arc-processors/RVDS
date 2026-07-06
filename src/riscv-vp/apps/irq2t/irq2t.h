/// @file   irq2t.h
/// @brief  multilevel chain configuration, shared trace state (to be removed)

#pragma once

#include <stdint.h>
#include "trap.h"

extern volatile uint32_t irq2t_trace_m_idx;
extern volatile uint32_t irq2t_trace_s_idx;

extern uint32_t irq2t_trace_m[];
extern uint32_t irq2t_trace_s[];
extern uint32_t irq2t_mtime_cmp;
extern uint32_t irq2t_stime_cmp;

void irq2t_stime_enable(void);

void irq2t_chain_config(unsigned iid, const trap_cfg_t *cfg, unsigned level);
