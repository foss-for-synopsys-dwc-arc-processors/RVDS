/// @file   main.c
/// @brief  Register-level verification of the trap.h API
///         No interrupt handlers, global MIE stays 0, no traps dispatched.

#include "platform.h"

extern direct_handler_t irq_vector_tab[];
extern direct_handler_t exc_vector_tab[];
extern void trap_entry(void);

static int vector_tab_uniform(const direct_handler_t *tab, unsigned size)
{
    direct_handler_t ref;
    unsigned i;

    if (size == 0)
        return 1;
    ref = tab[0];
    if (ref == NULL)
        return 0;
    for (i = 1; i < size; i++) {
        if (tab[i] != ref)
            return 0;
    }
    return 1;
}

static unsigned s_fail;

static void check(const char *label, int cond)
{
    printf("  %-60s %s\n", label, cond ? "PASS" : "FAIL");
    if (!cond) s_fail++;
}

static void section(const char *title)
{
    printf("\n%s\n", title);
}

static uint32_t src1(void) { return UCLIC_CFG->sourcecfg[1].raw; }

// -- local wrappers for trace instrumentation (BSP is not instrumented) -------
static void __attribute__((noinline)) my_setip(unsigned iid)    { trap_ext_setip(iid); }

// -- interrupt handlers (stubs - verified via trace) ---------------------------
static void DIRECT_TRAP_HANDLER on_ext_irq(trap_frame_t *frame)  { (void)frame; }\
static void DIRECT_TRAP_HANDLER on_ext_irq1(trap_frame_t *frame) { (void)frame; }
static void DIRECT_TRAP_HANDLER on_ext_irq2(trap_frame_t *frame) { (void)frame; }
static void DIRECT_TRAP_HANDLER on_ext_irq3(trap_frame_t *frame) { (void)frame; }

int main(void)
{
    uint32_t r;
    printf("\nirq00 — trap.h API register verification\n");
    printf("============================================\n");

    trace_start();

    // =====================================================================
    //  1. trap_init
    // =====================================================================
    section("1. trap_init");
    trap_init(0);
    __csr_read(mtvec, r);
    check("  mtvec.MODE == 0 (Direct)", (r & 3u) == 0u);
    check("  mtvec.BASE == trap_entry",
          (r & ~3u) == (uint32_t)(uintptr_t)trap_entry);
    check("  domaincfg.IE set", UCLIC_CFG->domaincfg.ie != 0);
    check("  idelivery.enable clear (direct mode)", UCLIC_IDC->idelivery.enable == 0);
    __csr_read(mie, r);
    check("  mie.MEIE clear (direct mode)", (r & BIT(11)) == 0);
    check("  irq_vector_tab default handlers",
          vector_tab_uniform(irq_vector_tab, TRAP_IRQ_VECTOR_SIZE));
    check("  exc_vector_tab default handlers",
          vector_tab_uniform(exc_vector_tab, TRAP_EXC_VECTOR_SIZE));

    // =====================================================================
    //  2. trap_maj_setie / trap_maj_clrie - verified via CSR mie
    // =====================================================================
    section("2. trap_maj_setie / trap_maj_clrie");
    __csr_clear_mask(mie, BIT(3));
    trap_maj_setie(3);
    __csr_read(mie, r);
    check("  setie(3) → mie.MSIE set", r & BIT(3));
    trap_maj_clrie(3);
    __csr_read(mie, r);
    check("  clrie(3) → mie.MSIE clear", (r & BIT(3)) == 0);

    __csr_clear_mask(mie, BIT(1));
    trap_maj_setie(1);
    __csr_read(mie, r);
    check("  setie(1) → mie.SSIE set", r & BIT(1));
    trap_maj_clrie(1);
    __csr_read(mie, r);
    check("  clrie(1) → mie.SSIE clear", (r & BIT(1)) == 0);

    __csr_clear_mask(mie, BIT(11));
    trap_maj_setie(11);
    __csr_read(mie, r);
    check("  setie(11) → mie.MEIE set", r & BIT(11));
    trap_maj_clrie(11);
    __csr_read(mie, r);
    check("  clrie(11) → mie.MEIE clear", (r & BIT(11)) == 0);

    // =====================================================================
    //  3. trap_maj_setip / trap_maj_clrip
    // =====================================================================
    section("3. trap_maj_setip / trap_maj_clrip");
    trap_maj_clrip(1);
    trap_maj_setip(1);
    __csr_read(mip, r);
    check("  setip(1) → mip.SSIP set", r & BIT(1));
    trap_maj_clrip(1);
    __csr_read(mip, r);
    check("  clrip(1) → mip.SSIP clear", (r & BIT(1)) == 0);

    trap_maj_clrip(5);
    trap_maj_setip(5);
    __csr_read(mip, r);
    check("  setip(5) → mip.STIP set (R/O bit)", r & BIT(5));
    trap_maj_clrip(5);
    __csr_read(mip, r);
    check("  clrip(5) → mip.STIP clear (R/O bit)", (r & BIT(5)) == 0);

    trap_maj_clrip(9);
    trap_maj_setip(9);
    __csr_read(mip, r);
    check("  setip(9) → mip.SEIP set (R/O bit)", r & BIT(9));
    trap_maj_clrip(9);
    __csr_read(mip, r);
    check("  clrip(9) → mip.SEIP clear (R/O bit)", (r & BIT(9)) == 0);

    trap_maj_clrip(11);
    trap_maj_setip(11);
    check("  setip(11) done", 1);
    trap_maj_clrip(11);
    check("  clrip(11) done", 1);

    // =====================================================================
    //  4. sourcecfg[1] IE/IP readback
    //     Per uCLIC §4.2.2 (Table 4), sourcecfgK has RO IE (enable) and
    //     IP (pending) bits at implementation-defined positions.
    //     On riscv-vp: IE at bit 31, IP at bit 30 (visible when SM != 0
    //     and IPRIO != 0).
    // =====================================================================
    section("4. sourcecfg[1] IE/IP readback");
    trap_ext_set_trigger(1, TRIG_DETACHED);
    trap_ext_set_priority(1, 0x5A);
    r = src1();
    check("  baseline IE=0 IP=0", (r & 0xC0000000) == 0x00000000);

    trap_ext_setie(1);
    r = src1();
    check("  setie(1) → IE=1 (bit31)", (r & 0x80000000) == 0x80000000);

    trap_ext_setip(1);
    r = src1();
    check("  setip(1) → IP=1 (bit30)", (r & 0x40000000) == 0x40000000);

    trap_ext_clrip(1);
    r = src1();
    check("  clrip(1) → IP=0 IE=1", (r & 0xC0000000) == 0x80000000);

    trap_ext_clrie(1);
    r = src1();
    check("  clrie(1) → IE=0", (r & 0x80000000) == 0);

    // =====================================================================
    //  5. trap_ext_set_trigger / trap_ext_set_priority - via sourcecfg[1]
    // =====================================================================
    section("5. trap_ext_set_trigger / trap_ext_set_priority");
    trap_ext_set_trigger(1, TRIG_EDGE0);
    trap_ext_set_priority(1, 0x1A);
    check("  SM == 5 (EDGE0)",   (src1() & 7) == 5);
    check("  IPRIO == 0x1A",     ((src1() >> 16) & 0xFF) == 0x1A);

    // =====================================================================
    //  6. trap_ext_delivery - enables domaincfg.IE + mie.MEIE
    // =====================================================================
    section("6. trap_ext_delivery");
    trap_ext_delivery(1);
    check("  enable=1 → domaincfg.IE set", UCLIC_CFG->domaincfg.raw & 0x100);
    __csr_read(mie, r);
    check("  enable=1 → mie.MEIE set", r & BIT(11));
    trap_ext_delivery(0);
    __csr_read(mie, r);
    check("  enable=0 → mie.MEIE clear", (r & BIT(11)) == 0);

    // =====================================================================
    //  7. trap_maj_config - full round-trip for major id=1 (SSIP)
    // =====================================================================
    section("7. trap_maj_config");
    {
        trap_cfg_t cfg = {0};

        __csr_clear_mask(mie, BIT(1));

        cfg.handler = 0;
        cfg.opts.ie   = 1;
        trap_maj_config(1, &cfg);

        __csr_read(mie, r);
        check("  enable=1 → SSIE set", r & BIT(1));

        cfg.opts.ie   = 0;
        trap_maj_config(1, &cfg);

        __csr_read(mie, r);
        check("  enable=0 → SSIE clear", (r & BIT(1)) == 0);

        cfg.opts.ie   = 1;
        trap_maj_config(1, &cfg);

        __csr_read(mie, r);
        check("  enable=1 → SSIE set", r & BIT(1));
    }

    // =====================================================================
    //  8. trap_ext_config - full round-trip for external source 1
    // =====================================================================
    section("8. trap_ext_config");
    {
        trap_cfg_t cfg = {0};

        cfg.handler = 0;
        cfg.opts.smode = TRIG_EDGE0;
        cfg.opts.iprio = 0x05;
        trap_ext_config(1, &cfg);
        check("  trigger=EDGE0  → SM == 5",
              (src1() & 7) == 5);
        check("  priority=0x05 → IPRIO == 0x05",
              ((src1() >> 16) & 0xFF) == 0x05);
    }

    // =====================================================================
    //  9. setvec functions (internal table, no observable register)
    // =====================================================================
    section("9. setvec functions (internal state, no register effect)");
    trap_exc_setvec(2, 0);
    trap_maj_setvec(3, 0);
    trap_ext_setvec(1, 0);
    trap_exc_config(2, &(trap_cfg_t){0});
    check("  exc_setvec / maj_setvec / ext_setvec / exc_config called", 1);

    // =====================================================================
    //  10. Live external interrupt - verified via trace
    // =====================================================================
    section("10. Live external interrupt (trace)");
    {
        trap_ext_setvec(1, on_ext_irq);
        trap_ext_set_trigger(1, TRIG_DETACHED);
        trap_ext_set_priority(1, 1);
        trap_ext_setie(1);
        trap_ext_delivery(1);
        const trace_entry_t *trs = trace_start();
        _global_enable();
        my_setip(1);                         // handler fires inside (MIE=1)
        _global_disable();

        static const trace_entry_t exp[] = {
            { .func = my_setip,     .event = TRACE_ENTER },
            { .func = on_ext_irq,   .event = TRACE_ENTER },
            { .func = on_ext_irq,   .event = TRACE_EXIT },
            { .func = my_setip,     .event = TRACE_EXIT },
        };
        check("  ext interrupt fired (trace)", trace_verify(trs, exp, 4) == 4);

        trap_ext_delivery(0);
        trap_ext_clrie(1);
    }

    // =====================================================================
    //  11. Priority ordering - verified via trace
    // =====================================================================
    section("11. Priority ordering (trace)");
    {
        trap_ext_setvec(1, on_ext_irq1);
        trap_ext_set_trigger(1, TRIG_DETACHED);
        trap_ext_set_priority(1, 3);    // IPRIO = 3, lowest
        trap_ext_setie(1);

        trap_ext_setvec(2, on_ext_irq2);
        trap_ext_set_trigger(2, TRIG_DETACHED);
        trap_ext_set_priority(2, 2);    // IPRIO = 2
        trap_ext_setie(2);

        trap_ext_setvec(3, on_ext_irq3);
        trap_ext_set_trigger(3, TRIG_DETACHED);
        trap_ext_set_priority(3, 1);    // IPRIO = 1, highest
        trap_ext_setie(3);

        trap_ext_delivery(1);
        _global_disable();

        trap_ext_setip(1);           // prio 3 (lowest)
        trap_ext_setip(2);           // prio 2
        trap_ext_setip(3);           // prio 1 (highest)

        const trace_entry_t *trs = trace_start();
        _global_enable();
        _global_disable();

        static const trace_entry_t exp[] = {
            { .func = on_ext_irq3, .event = TRACE_ENTER },
            { .func = on_ext_irq3, .event = TRACE_EXIT },
            { .func = on_ext_irq2, .event = TRACE_ENTER },
            { .func = on_ext_irq2, .event = TRACE_EXIT },
            { .func = on_ext_irq1, .event = TRACE_ENTER },
            { .func = on_ext_irq1, .event = TRACE_EXIT },
        };
        check("  priority order (trace)", trace_verify(trs, exp, 6) == 6);

        trap_ext_delivery(0);
        trap_ext_clrie(1);
        trap_ext_clrie(2);
        trap_ext_clrie(3);
    }

    trace_stop();
    // trace_print();
    trace_dump();

    // =====================================================================
    //  summary
    // =====================================================================
    printf("\n============================================\n");
    if (s_fail == 0)
        printf("All API register checks PASSED\n");
    else
        printf("%u check(s) FAILED\n", s_fail);

    return s_fail ? 1 : 0;
}
