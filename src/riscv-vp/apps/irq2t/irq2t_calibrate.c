/// @file   irq2t_calibrate.c
/// @brief  CALIBRATE - stores instructions retired at M-timer fire (100 timer ticks)

#include "irq2t.h"
#include "config.h"
#include "platform.h"
#include "stdio.h"

static void VECTORED_TRAP_HANDLER on_m_timer(void)
{
    uint32_t value;

    // __csr_read(cycle, value);
    __csr_read(instret, value);
    irq2t_trace_m[irq2t_trace_m_idx++] = value;

    irq2t_mtime_cmp += IRQ2T_TM_INTERVAL;
    *(volatile uint32_t *)MTIME_CMP = irq2t_mtime_cmp;
    (void)UCLIC_IDC->compli.raw;
}

static void VECTORED_TRAP_HANDLER on_s_timer(void)
{
    trap_maj_clrie(IRQ2T_TIMER_S_ID);
    (void)UCLIC_IDC->compli.raw;
}

void irq2t_config(void)
{
    static const trap_cfg_t cfg_m = {
        .handler = on_m_timer,
        .opts = { .smode = TRIG_LEVEL1, .level = IRQ2T_VECT_LEVEL_SAME, .iprio = 0, .ie = 1 },
    };
    static const trap_cfg_t cfg_s = {
        .handler = on_s_timer,
        .opts = { .smode = TRIG_LEVEL1, .level = IRQ2T_VECT_LEVEL_SAME, .iprio = 1, .ie = 1 },
    };

    trap_ext_config(IRQ2T_TIMER_M_ID, &cfg_m);
    trap_ext_config(IRQ2T_TIMER_S_ID, &cfg_s);
}
