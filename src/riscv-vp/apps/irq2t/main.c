/// @file   main.c
/// @brief  irq2t - concurrent timer interrupt performance test

#include "irq2t.h"
#include "config.h"
#include "platform.h"
#include "stdio.h"

void irq2t_config(void);

uint32_t irq2t_trace_m[IRQ2T_TRACE_SIZE];
uint32_t irq2t_trace_s[IRQ2T_TRACE_SIZE];
volatile uint32_t irq2t_trace_m_idx;
volatile uint32_t irq2t_trace_s_idx;

uint32_t irq2t_mtime_cmp;
uint32_t irq2t_stime_cmp;
uint32_t irq2t_timecmp0;

static int irq2t_trace_active(void)
{
    return irq2t_trace_m_idx < IRQ2T_TRACE_SIZE &&
           irq2t_trace_s_idx < IRQ2T_TRACE_SIZE &&
           irq2t_mtime_cmp <= UINT32_MAX - IRQ2T_TM_INTERVAL &&
           irq2t_stime_cmp <= UINT32_MAX - IRQ2T_TS_INTERVAL;
}

static void irq2t_timers_arm(void)
{
    uint32_t time;

    __csr_read(time, time);

    irq2t_timecmp0 = irq2t_mtime_cmp = irq2t_stime_cmp =
        time + IRQ2T_TM_INTERVAL;

    *(volatile uint32_t *)(MTIME_CMP + 4) = 0;
    *(volatile uint32_t *)MTIME_CMP = irq2t_mtime_cmp;
    __csr_write(stimecmph, 0);
    __csr_write(stimecmp, irq2t_stime_cmp);
    trap_maj_setie(IRQ2T_TIMER_M_ID);
    trap_maj_setie(IRQ2T_TIMER_S_ID);
    __csr_set_mask(mie, BIT(IRQ2T_TIMER_M_ID));
    __csr_set_mask(mie, BIT(IRQ2T_TIMER_S_ID));

    printf("irq2t: initial timecmp=%u (time=%u)\n",
           (unsigned)irq2t_timecmp0, (unsigned)time);
}

static void irq2t_timers_stop(void)
{
    trap_maj_clrie(IRQ2T_TIMER_M_ID);
    trap_maj_clrie(IRQ2T_TIMER_S_ID);
}

static void irq2t_trace_dump(void)
{
    FILE *fp = fopen(IRQ2T_TRACE_DUMP_PATH, "w");
    uint32_t i;

    if (!fp) {
        printf("irq2t: failed to open %s\n", IRQ2T_TRACE_DUMP_PATH);
        return;
    }

    fprintf(fp, "# irq2t trace config=%s Tm=%u Ts=%u timecmp0=%u\n",
            IRQ2T_CONFIG_NAME, (unsigned)IRQ2T_TM_INTERVAL,
            (unsigned)IRQ2T_TS_INTERVAL, (unsigned)irq2t_timecmp0);
    fprintf(fp, "M %u\n", (unsigned)irq2t_trace_m_idx);
    for (i = 0; i < irq2t_trace_m_idx; i++)
        fprintf(fp, "%lu\n", (unsigned long)irq2t_trace_m[i]);
    fprintf(fp, "S %u\n", (unsigned)irq2t_trace_s_idx);
    for (i = 0; i < irq2t_trace_s_idx; i++)
        fprintf(fp, "%lu\n", (unsigned long)irq2t_trace_s[i]);

    fclose(fp);
    printf("irq2t: dumped trace to %s (M=%u S=%u)\n",
           IRQ2T_TRACE_DUMP_PATH,
           (unsigned)irq2t_trace_m_idx,
           (unsigned)irq2t_trace_s_idx);
}

int main(void)
{
    printf("\nirq2t — timer interrupt performance test\n");
    printf("config=%s Tm=%u Ts=%u trace=%u\n",
           IRQ2T_CONFIG_NAME,
           (unsigned)IRQ2T_TM_INTERVAL,
           (unsigned)IRQ2T_TS_INTERVAL,
           (unsigned)IRQ2T_TRACE_SIZE);

    trap_init(3);
    trap_ext_threshold(0);
    trap_ext_delivery(1);

    irq2t_stime_enable();
    irq2t_config();
    _global_enable();
    irq2t_timers_arm();

    while (irq2t_trace_active())
        __asm__ volatile("" ::: "memory");

    _global_disable();
    irq2t_timers_stop();
    irq2t_trace_dump();

    return 0;
}
