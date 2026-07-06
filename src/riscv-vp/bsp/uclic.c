/// @file   uclic.c
/// @brief  Unified trap.h API - direct, vectored, nested-direct, nested-vectored

#include "config.h"
#include "arch.h"
#include "stdio.h"
#include "uclic.h"
#include "trap.h"

// ===========================================================================
//  shared - trap frame, defaults, vector tables, framework
// ===========================================================================

struct trap_frame {
    uint32_t ra;
    uint32_t sp;
    uint32_t t0;
    uint32_t t1;
    uint32_t t2;
    uint32_t t3;
    uint32_t t4;
    uint32_t t5;
    uint32_t t6;
    uint32_t a0;
    uint32_t a1;
    uint32_t a2;
    uint32_t a3;
    uint32_t a4;
    uint32_t a5;
    uint32_t a6;
    uint32_t a7;
    uint32_t mcause;
    uint32_t mstatus;
    uint32_t mepc;
};

static void default_handler_direct(trap_frame_t *frame)
{
    uint32_t mtval;
    __csr_read(mtval, mtval);
    printf("FATAL: unhandled trap mcause=0x%x mepc=0x%x mtval=0x%x\n",
           (unsigned)frame->mcause,
           (unsigned)frame->mepc,
           (unsigned)mtval);
    for (;;)
        asm volatile("wfi");
}

static void VECTORED_TRAP_HANDLER default_handler_vectored(void)
{
    uint32_t mcause, mepc, mtval;

    __csr_read(mcause, mcause);
    __csr_read(mepc, mepc);
    __csr_read(mtval, mtval);
    printf("FATAL: unhandled trap mcause=0x%x mepc=0x%x mtval=0x%x\n",
           (unsigned)mcause, (unsigned)mepc, (unsigned)mtval);
    for (;;)
        asm volatile("wfi");
}

extern uint32_t irq_vector_tab[];
extern uint32_t exc_vector_tab[];

extern void trap_entry(void);
extern void exc_proxy(void);
extern void ext_proxy(void);
extern void chain_proxy(void);

static void set_vector_jump(uint32_t *slot, void (*target)(void))
{
    uintptr_t base = (uintptr_t)slot;
    uint32_t o = (uint32_t)(int32_t)((uintptr_t)target - base);

    *slot = 0x6fu
        | (o & 0x000ff000u)
        | ((o & 0x00100000u) << 11)
        | ((o & 0x00000800u) << 9)
        | ((o & 0x000007feu) << 20);
}

static inline unsigned trap_mtvec_mode(void)
{
    uint32_t v;
    __csr_read(mtvec, v);
    return v & 3u;
}

static void init_vector_tables(unsigned mode)
{
    unsigned i;

    switch (mode) {
    case 0u:
    case 2u:
        for (i = 0; i < TRAP_IRQ_VECTOR_SIZE; i++)
            irq_vector_tab[i] = (uint32_t)(uintptr_t)default_handler_direct;
        for (i = 0; i < TRAP_EXC_VECTOR_SIZE; i++)
            exc_vector_tab[i] = (uint32_t)(uintptr_t)default_handler_direct;
        break;
    case 1u:
        for (i = 0; i < TRAP_IRQ_VECTOR_SIZE; i++)
            set_vector_jump(&irq_vector_tab[i], default_handler_vectored);
        for (i = 0; i < TRAP_EXC_VECTOR_SIZE; i++)
            set_vector_jump(&exc_vector_tab[i], default_handler_vectored);
        break;
    case 3u:
        for (i = 0; i < TRAP_IRQ_VECTOR_SIZE; i++)
            irq_vector_tab[i] = (uint32_t)(uintptr_t)default_handler_vectored;
        for (i = 0; i < TRAP_EXC_VECTOR_SIZE; i++)
            exc_vector_tab[i] = (uint32_t)(uintptr_t)default_handler_vectored;
        break;
    default:
        break;
    }
}

void trap_irq_setvec(unsigned id, void *fn);

void trap_init(unsigned mode)
{
    if (mode > 3u)
        return;

    init_vector_tables(mode);

    switch (mode) {
    case 0u:
        __csr_write(mtvec, (uint32_t)(uintptr_t)trap_entry);
        UCLIC_CFG->domaincfg.ie = 1;
        break;
    case 1u:
        __csr_write(mtvec, (uint32_t)(uintptr_t)irq_vector_tab | 1u);
        trap_irq_setvec(0, (void *)exc_proxy);
        set_vector_jump(&irq_vector_tab[11], ext_proxy);
        UCLIC_CFG->domaincfg.ie = 1;
        __csr_write(mscratch, (uint32_t)UCLIC_IDC);
        break;
    case 2u:
        __csr_write(mtvec, (uint32_t)(uintptr_t)trap_entry | 2u);
        UCLIC_CFG->domaincfg.ie = 1;
        UCLIC_IDC->idelivery.enable = 1;
        UCLIC_IDC->idelivery.llen = UCLIC_LLEN;
        __csr_set_mask(mie, BIT(11));
        break;
    case 3u:
        __csr_write(mtvec, (uint32_t)(uintptr_t)irq_vector_tab | 3u);
        trap_irq_setvec(0, (void *)exc_proxy);
        UCLIC_CFG->domaincfg.ie = 1;
        UCLIC_IDC->idelivery.enable = 1;
        UCLIC_IDC->idelivery.llen = UCLIC_LLEN;
        __csr_set_mask(mie, BIT(11));
        break;
    default:
        break;
    }
}

/* Joined irq_vector_tab - major + external; uclic.c internal, not in trap.h */
void trap_irq_setvec(unsigned id, void *fn)
{
    unsigned mode;

    if (id >= TRAP_IRQ_VECTOR_SIZE)
        return;

    mode = trap_mtvec_mode();
    switch (mode) {
    case 1u:
        if (id == 11u)
            return;
        {
            void (*target)(void) = fn ? (void (*)(void))fn : default_handler_vectored;
            set_vector_jump(&irq_vector_tab[id], target);
        }
        break;
    case 3u:
        irq_vector_tab[id] = fn
            ? (uint32_t)(uintptr_t)fn
            : (uint32_t)(uintptr_t)default_handler_vectored;
        break;
    case 0u:
    case 2u:
        irq_vector_tab[id] = fn
            ? (uint32_t)(uintptr_t)fn
            : (uint32_t)(uintptr_t)default_handler_direct;
        break;
    default:
        break;
    }
}

// ===========================================================================
//  exceptions
// ===========================================================================

void trap_exc_setvec(unsigned code, void *fn)
{
    unsigned mode;

    if (code >= TRAP_EXC_VECTOR_SIZE)
        return;

    mode = trap_mtvec_mode();
    switch (mode) {
    case 1u: {
        void (*target)(void) = fn ? (void (*)(void))fn : default_handler_vectored;
        set_vector_jump(&exc_vector_tab[code], target);
        break;
    }
    case 3u:
        exc_vector_tab[code] = fn
            ? (uint32_t)(uintptr_t)fn
            : (uint32_t)(uintptr_t)default_handler_vectored;
        break;
    case 0u:
    case 2u:
        exc_vector_tab[code] = fn
            ? (uint32_t)(uintptr_t)fn
            : (uint32_t)(uintptr_t)default_handler_direct;
        break;
    default:
        break;
    }
}

void trap_exc_config(unsigned code, const trap_cfg_t *cfg)
{
    if (cfg->handler)
        trap_exc_setvec(code, cfg->handler);
}

// ===========================================================================
//  major
// ===========================================================================

void trap_maj_setvec(unsigned id, void *fn)
    __attribute__((alias("trap_irq_setvec")));

void trap_maj_setie(unsigned id)
{
    switch (trap_mtvec_mode()) {
    case 2u:
    case 3u:
        trap_ext_setie(id);
        break;
    case 0u:
    case 1u:
        __csr_set_mask(mie, BIT(id));
        break;
    default:
        break;
    }
}

void trap_maj_clrie(unsigned id)
{
    switch (trap_mtvec_mode()) {
    case 2u:
    case 3u:
        trap_ext_clrie(id);
        break;
    case 0u:
    case 1u:
        __csr_clear_mask(mie, BIT(id));
        break;
    default:
        break;
    }
}

void trap_maj_setip(unsigned id)
{
    switch (trap_mtvec_mode()) {
    case 2u:
    case 3u:
        trap_ext_setip(id);
        break;
    case 0u:
    case 1u:
        __csr_set_mask(mip, BIT(id));
        break;
    default:
        break;
    }
}

void trap_maj_clrip(unsigned id)
{
    switch (trap_mtvec_mode()) {
    case 2u:
    case 3u:
        trap_ext_clrip(id);
        break;
    case 0u:
    case 1u:
        __csr_clear_mask(mip, BIT(id));
        break;
    default:
        break;
    }
}

void trap_maj_config(unsigned id, const trap_cfg_t *cfg)
{
    switch (trap_mtvec_mode()) {
    case 2u:
    case 3u:
        trap_ext_config(id, cfg);
        break;
    case 0u:
    case 1u:
        if (cfg) {
            __csr_clear_mask(mie, BIT(id));

            trap_maj_setvec(id, cfg->handler);

            if (cfg->opts.ie)
                __csr_set_mask(mie, BIT(id));
        }
        break;
    default:
        break;
    }
}

// ===========================================================================
//  external
// ===========================================================================

void trap_ext_setvec(unsigned iid, void *fn)
    __attribute__((alias("trap_irq_setvec")));

void trap_ext_set_trigger(unsigned iid, trig_mode_t mode)
{
    UCLIC_CFG->sourcecfg[iid].smode = mode;
}

void trap_ext_set_priority(unsigned iid, unsigned priority)
{
    UCLIC_CFG->sourcecfg[iid].iprio = priority;
}

void trap_ext_set_priority_ex(unsigned iid, unsigned level, unsigned priority)
{
#if UCLIC_LLEN > 0
    UCLIC_CFG->sourcecfg[iid].level = level;
    UCLIC_CFG->sourcecfg[iid].iprio = priority;
#else
    (void)level;
    UCLIC_CFG->sourcecfg[iid].iprio = priority;
#endif
}

void trap_ext_setie(unsigned iid)
{
    UCLIC_CFG->setienum = iid;
}

void trap_ext_clrie(unsigned iid)
{
    UCLIC_CFG->clrienum = iid;
}

void trap_ext_setip(unsigned iid)
{
    UCLIC_CFG->setipnum = iid;
}

void trap_ext_clrip(unsigned iid)
{
    UCLIC_CFG->clripnum = iid;
}

void trap_ext_delivery(unsigned enable)
{
    UCLIC_CFG->domaincfg.ie = enable;
    UCLIC_IDC->idelivery.enable = enable;
    if (enable)
        __csr_set_mask(mie, BIT(11));
    else
        __csr_clear_mask(mie, BIT(11));
}

void trap_ext_threshold(uint32_t threshold)
{
    UCLIC_IDC->ithreshold.threshold = threshold;
}

void trap_ext_config(unsigned iid, const trap_cfg_t *cfg)
{
    if (cfg) {
        trap_ext_clrie(iid);

        trap_irq_setvec(iid, cfg->handler);

        UCLIC_CFG->sourcecfg[iid].raw = cfg->opts.raw;

        if (cfg->opts.ie)
            trap_ext_setie(iid);
    }
}

// ===========================================================================
//  chained (lowest preemption level, mode 3)
// ===========================================================================

static void default_chain_handler(trap_frame_t *frame)
{
    (void)frame;
    printf("FATAL: unregistered chain handler\n");
    for (;;)
        asm volatile("wfi");
}

chain_handler_t chain_vector_tab[TRAP_IRQ_VECTOR_SIZE] = {
    [0 ... TRAP_IRQ_VECTOR_SIZE - 1] = default_chain_handler,
};

void trap_chain_setvec(unsigned iid, chain_handler_t handler)
{
    if (iid >= TRAP_IRQ_VECTOR_SIZE)
        return;

    trap_irq_setvec(iid, chain_proxy);
    chain_vector_tab[iid] = handler ? handler : default_chain_handler;
}

void trap_chain_set_priority(unsigned iid, unsigned priority)
{
#if UCLIC_LLEN > 0
    trap_ext_set_priority_ex(iid, (1U << UCLIC_LLEN) - 1U, priority);
#else
    trap_ext_set_priority(iid, priority);
#endif
    trap_irq_setvec(iid, chain_proxy);
}

void trap_chain_config(unsigned iid, const trap_cfg_t *cfg)
{
    if (cfg) {
        trap_ext_clrie(iid);

        trap_chain_setvec(iid, cfg->handler);

        UCLIC_CFG->sourcecfg[iid].raw = cfg->opts.raw;
#if UCLIC_LLEN > 0
        UCLIC_CFG->sourcecfg[iid].level = (1U << UCLIC_LLEN) - 1U;
#endif

        if (cfg->opts.ie)
            trap_ext_setie(iid);
    }
}

void trap_chain_set_trigger(unsigned iid, trig_mode_t mode) __attribute__((weak, alias("trap_ext_set_trigger")));
void trap_chain_setie(unsigned iid) __attribute__((weak, alias("trap_ext_setie")));
void trap_chain_clrie(unsigned iid) __attribute__((weak, alias("trap_ext_clrie")));
void trap_chain_setip(unsigned iid) __attribute__((weak, alias("trap_ext_setip")));
void trap_chain_clrip(unsigned iid) __attribute__((weak, alias("trap_ext_clrip")));
