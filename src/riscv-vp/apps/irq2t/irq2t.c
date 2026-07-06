/// @file   irq2t.c
/// @brief  irq2t.c - SSTC enable and chained IRQ config

#include "irq2t.h"
#include "platform.h"

void irq2t_stime_enable(void)
{
    uint32_t menvcfgh;

    __csr_read(menvcfgh, menvcfgh);
    menvcfgh |= (1u << CSR_MENVCFGH_STCE_BIT);
    __csr_write(menvcfgh, menvcfgh);
}

void irq2t_chain_config(unsigned iid, const trap_cfg_t *cfg, unsigned level)
{
    if (!cfg)
        return;

    trap_ext_clrie(iid);
    trap_chain_setvec(iid, cfg->handler);
    UCLIC_CFG->sourcecfg[iid].raw = cfg->opts.raw;
#if UCLIC_LLEN > 0
    UCLIC_CFG->sourcecfg[iid].level = level;
#endif
    if (cfg->opts.ie)
        trap_ext_setie(iid);
}
