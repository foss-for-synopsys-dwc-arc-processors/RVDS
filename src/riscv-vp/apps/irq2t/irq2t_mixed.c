/// @file   irq2t_mixed.c
/// @brief  Mixed - nested-vectored M@L6, chained S@L7

#include "irq2t.h"
#include "platform.h"

static void NESTED_VECTORED_TRAP_HANDLER on_m_timer(void)
{
    nested_vectored_csr_t nest;

    NESTED_VECTORED_PROLOGUE(nest);
    {
        uint32_t t;

        __csr_read(time, t);
        irq2t_trace_m[irq2t_trace_m_idx++] = t;
    }
    irq2t_mtime_cmp += IRQ2T_TM_INTERVAL;
    *(volatile uint32_t *)MTIME_CMP = irq2t_mtime_cmp;
    NESTED_VECTORED_EPILOGUE(nest);
}

static void CHAINED_TRAP_HANDLER on_s_timer(trap_frame_t *frame)
{
    uint32_t t;

    (void)frame;
    __csr_read(time, t);
    irq2t_trace_s[irq2t_trace_s_idx++] = t;
    irq2t_stime_cmp += IRQ2T_TS_INTERVAL;
    __csr_write(stimecmp, irq2t_stime_cmp);
}

void irq2t_config(void)
{
    static const trap_cfg_t cfg_m = {
        .handler = on_m_timer,
        .opts = { .smode = TRIG_LEVEL1, .level = IRQ2T_CHAIN_LEVEL_HI, .iprio = 0, .ie = 1 },
    };
    static const trap_cfg_t cfg_s = {
        .handler = on_s_timer,
        .opts = { .smode = TRIG_LEVEL1, .iprio = 0, .ie = 1 },
    };

    trap_ext_config(IRQ2T_TIMER_M_ID, &cfg_m);
    irq2t_chain_config(IRQ2T_TIMER_S_ID, &cfg_s, IRQ2T_CHAIN_LEVEL_LO);
}
