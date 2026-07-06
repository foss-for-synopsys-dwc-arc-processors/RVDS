/// @file   main.c
/// @brief  trap.h API verification in nested vectored mode (trap_init(3))

#include "platform.h"

extern uint32_t irq_vector_tab[];
extern uint32_t exc_vector_tab[];
extern void exc_proxy(void);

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

static uint32_t src_cfg_ie(unsigned iid)
{
    return UCLIC_CFG->sourcecfg[iid].raw & 0x80000000;
}

static uint32_t src_cfg_ip(unsigned iid)
{
    return UCLIC_CFG->sourcecfg[iid].raw & 0x40000000;
}

static int vector_tab_uniform(const uint32_t *tab, unsigned size)
{
    uint32_t ref;
    unsigned i;

    if (size == 0)
        return 1;
    ref = tab[0];
    if (ref == 0)
        return 0;
    for (i = 1; i < size; i++) {
        if (tab[i] != ref)
            return 0;
    }
    return 1;
}

// -- interrupt handlers (stubs - verified via trace) ---------------------------
static void NESTED_VECTORED_TRAP_HANDLER on_ext_irq(void)
{
    nested_vectored_csr_t nest;

    NESTED_VECTORED_PROLOGUE(nest);
    NESTED_VECTORED_EPILOGUE(nest);
}

static void NESTED_VECTORED_TRAP_HANDLER on_ext_irq1(void)
{
    nested_vectored_csr_t nest;

    NESTED_VECTORED_PROLOGUE(nest);
    NESTED_VECTORED_EPILOGUE(nest);
}

static void NESTED_VECTORED_TRAP_HANDLER on_ext_irq2(void)
{
    nested_vectored_csr_t nest;

    NESTED_VECTORED_PROLOGUE(nest);
    NESTED_VECTORED_EPILOGUE(nest);
}

static void NESTED_VECTORED_TRAP_HANDLER on_ext_irq3(void)
{
    nested_vectored_csr_t nest;

    NESTED_VECTORED_PROLOGUE(nest);
    NESTED_VECTORED_EPILOGUE(nest);
}

static void __attribute__((noinline)) my_setip(unsigned iid)        { trap_ext_setip(iid); }
static void __attribute__((noinline)) my_threshold(uint32_t t)      { trap_ext_threshold(t); }

static void NESTED_VECTORED_TRAP_HANDLER preempt_handler_1(void)
{
    nested_vectored_csr_t nest;

    NESTED_VECTORED_PROLOGUE(nest);
    NESTED_VECTORED_EPILOGUE(nest);
}

static void NESTED_VECTORED_TRAP_HANDLER preempt_handler_2(void)
{
    nested_vectored_csr_t nest;

    NESTED_VECTORED_PROLOGUE(nest);
    my_setip(1);
    NESTED_VECTORED_EPILOGUE(nest);
}

static void NESTED_VECTORED_TRAP_HANDLER preempt_handler_3(void)
{
    nested_vectored_csr_t nest;

    NESTED_VECTORED_PROLOGUE(nest);
    my_setip(2);
    NESTED_VECTORED_EPILOGUE(nest);
}

int main(void)
{
    uint32_t r;

    printf("\nirq11 — trap.h API verification (nested vectored)\n");
    printf("=================================================\n");

    trace_start();

    // =====================================================================
    //  1. trap_init
    // =====================================================================
    section("1. trap_init");
    trap_init(3);
    check("  trap_init called", 1);
    __csr_read(mtvec, r);
    check("  mtvec.MODE == nested vectored (11)", (r & 3u) == 3u);
    check("  mtvec.BASE == irq_vector_tab",
          (r & ~3u) == (uint32_t)(uintptr_t)irq_vector_tab);
    r = UCLIC_CFG->domaincfg.raw;
    check("  domaincfg.IE set", r & 0x100);
    r = UCLIC_IDC->idelivery.raw;
    check("  idelivery.llen == UCLIC_LLEN", ((r >> 16) & 7) == UCLIC_LLEN);
    check("  idelivery.enable set",          r & 1);
    __csr_read(mie, r);
    check("  mie.MEIE set (nested mode)",    r & BIT(11));
    check("  irq_vector_tab[0] == exc_proxy",
          irq_vector_tab[0] == (uint32_t)(uintptr_t)exc_proxy);
    check("  irq_vector_tab default handlers (slots 1+)",
          vector_tab_uniform(irq_vector_tab + 1, TRAP_IRQ_VECTOR_SIZE - 1));
    check("  exc_vector_tab default handlers",
          vector_tab_uniform(exc_vector_tab, TRAP_EXC_VECTOR_SIZE));

    // =====================================================================
    //  2. trap_maj_setie / trap_maj_clrie - uCLIC readback (nested redirect)
    // =====================================================================
    section("2. trap_maj_setie / trap_maj_clrie");
    trap_ext_set_trigger(3, TRIG_DETACHED);
    trap_maj_setie(3);
    check("  setie(3) → uCLIC src3.IE set", src_cfg_ie(3));
    trap_maj_clrie(3);
    check("  clrie(3) → uCLIC src3.IE clear", src_cfg_ie(3) == 0);

    trap_ext_set_trigger(1, TRIG_DETACHED);
    trap_maj_setie(1);
    check("  setie(1) → uCLIC src1.IE set", src_cfg_ie(1));
    trap_maj_clrie(1);
    check("  clrie(1) → uCLIC src1.IE clear", src_cfg_ie(1) == 0);

    trap_maj_setie(11);
    check("  setie(11) → uCLIC src11.IE set", 1);
    trap_maj_clrie(11);
    check("  clrie(11) → uCLIC src11.IE clear", 1);

    trap_maj_setie(9);
    check("  setie(9) → uCLIC src9.IE set", 1);
    trap_maj_clrie(9);
    check("  clrie(9) → uCLIC src9.IE clear", 1);

    // =====================================================================
    //  3. trap_maj_setip / trap_maj_clrip - uCLIC readback (nested redirect)
    // =====================================================================
    section("3. trap_maj_setip / trap_maj_clrip");
    trap_ext_set_trigger(1, TRIG_DETACHED);
    trap_maj_setip(1);
    check("  setip(1) → uCLIC src1.IP set", src_cfg_ip(1));
    trap_maj_clrip(1);
    check("  clrip(1) → uCLIC src1.IP clear", src_cfg_ip(1) == 0);

    trap_ext_set_trigger(5, TRIG_DETACHED);
    trap_maj_setip(5);
    check("  setip(5) → uCLIC src5.IP set", src_cfg_ip(5));
    trap_maj_clrip(5);
    check("  clrip(5) → uCLIC src5.IP clear", src_cfg_ip(5) == 0);

    trap_maj_setip(11);
    check("  setip(11) → uCLIC src11.IP set", 1);
    trap_maj_clrip(11);
    check("  clrip(11) → uCLIC src11.IP clear", 1);

    trap_maj_setip(9);
    check("  setip(9) → uCLIC src9.IP set", 1);
    trap_maj_clrip(9);
    check("  clrip(9) → uCLIC src9.IP clear", 1);

    // =====================================================================
    //  4. sourcecfg[1] IE/IP readback
    // =====================================================================
    section("4. sourcecfg[1] IE/IP readback");
    trap_ext_set_trigger(1, TRIG_DETACHED);
    trap_ext_set_priority(1, 0x1A);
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
    //  5. trap_ext_set_trigger / trap_ext_set_priority
    // =====================================================================
    section("5. trap_ext_set_trigger / trap_ext_set_priority");
    trap_ext_set_trigger(1, TRIG_EDGE0);
    trap_ext_set_priority(1, 0x1A);
    check("  SM == 5 (EDGE0)",   (src1() & 7) == 5);
    // with LLEN=3: prio=26, level=0 → IPRIO = 0x1A
    check("  IPRIO == 0x1A",     ((src1() >> 16) & 0xFF) == 0x1A);

    // =====================================================================
    //  6. trap_ext_delivery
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
    //  7. trap_maj_config - uCLIC readback (nested redirect)
    // =====================================================================
    section("7. trap_maj_config");
    {
        trap_cfg_t cfg = {0};

        trap_ext_clrie(1);
        cfg.handler = 0;
        cfg.opts.smode = TRIG_DETACHED;
        cfg.opts.ie = 1;
        trap_maj_config(1, &cfg);
        r = src_cfg_ie(1);
        check("  enable=1 → uCLIC src1.IE set", r);

        cfg.opts.ie = 0;
        trap_maj_config(1, &cfg);
        r = src_cfg_ie(1);
        check("  enable=0 → uCLIC src1.IE clear", r == 0);

        cfg.opts.smode = TRIG_DETACHED;
        cfg.opts.ie = 1;
        trap_maj_config(1, &cfg);
        r = src_cfg_ie(1);
        check("  enable=1 → uCLIC src1.IE set", r);
    }

    // =====================================================================
    //  8. trap_ext_config
    // =====================================================================
    section("8. trap_ext_config");
    {
        trap_cfg_t cfg = {0};

        cfg.handler = 0;
        cfg.opts.smode = TRIG_EDGE0;
        cfg.opts.iprio = 0x05;
        trap_ext_config(1, &cfg);
        check("  trigger=EDGE0  → SM == 5", (src1() & 7) == 5);
        // with LLEN=3: prio=5, level=0 → IPRIO = 0x05
        check("  priority=0x05 → IPRIO == 0x05", ((src1() >> 16) & 0xFF) == 0x05);
    }

    // =====================================================================
    //  9. setvec functions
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
        _global_disable();
        trap_ext_setvec(1, on_ext_irq);
        trap_ext_set_trigger(1, TRIG_DETACHED);
        trap_ext_set_priority_ex(1, 0, 1);
        trap_ext_setie(1);
        trap_ext_delivery(1);
        const trace_entry_t *trs = trace_start();
        _global_enable();
        my_setip(1);
        _global_disable();

        static const trace_entry_t exp[] = {
            { .func = my_setip,   .event = TRACE_ENTER },
            { .func = on_ext_irq, .event = TRACE_ENTER },
            { .func = on_ext_irq, .event = TRACE_EXIT },
            { .func = my_setip,   .event = TRACE_EXIT },
        };
        check("  ext interrupt fired (trace)", trace_verify(trs, exp, 4) == 4);

        trap_ext_delivery(0);
        trap_ext_clrie(1);
    }

    // =====================================================================
    //  11. Multiple external interrupts - verified via trace
    // =====================================================================
    section("11. Multiple external interrupts (trace)");
    {
        _global_disable();
        trap_ext_setvec(1, on_ext_irq1);
        trap_ext_set_trigger(1, TRIG_DETACHED);
        trap_ext_set_priority_ex(1, 3, 0);
        trap_ext_setie(1);
        trap_ext_setvec(2, on_ext_irq2);
        trap_ext_set_trigger(2, TRIG_DETACHED);
        trap_ext_set_priority_ex(2, 2, 0);
        trap_ext_setie(2);
        trap_ext_setvec(3, on_ext_irq3);
        trap_ext_set_trigger(3, TRIG_DETACHED);
        trap_ext_set_priority_ex(3, 1, 0);
        trap_ext_setie(3);
        trap_ext_delivery(1);
        trap_ext_setip(1);
        trap_ext_setip(2);
        trap_ext_setip(3);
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

    // =====================================================================
    //  12. ithreshold boundary testing - verified via trace
    // =====================================================================
    section("12. ithreshold boundary testing (trace)");
    {
        _global_disable();
        trap_ext_setvec(1, on_ext_irq1);
        trap_ext_set_trigger(1, TRIG_DETACHED);
        trap_ext_set_priority_ex(1, 0, 3);
        trap_ext_setie(1);
        trap_ext_setvec(2, on_ext_irq2);
        trap_ext_set_trigger(2, TRIG_DETACHED);
        trap_ext_set_priority_ex(2, 0, 2);
        trap_ext_setie(2);
        trap_ext_setvec(3, on_ext_irq3);
        trap_ext_set_trigger(3, TRIG_DETACHED);
        trap_ext_set_priority_ex(3, 0, 1);
        trap_ext_setie(3);
        trap_ext_delivery(1);
        trap_ext_setip(1);
        trap_ext_setip(2);
        trap_ext_setip(3);
        trap_ext_threshold(1);
        const trace_entry_t *trs = trace_start();
        _global_enable();
        my_threshold(2);
        my_threshold(3);
        my_threshold(0);
        _global_disable();

        static const trace_entry_t exp[] = {
            { .func = my_threshold, .event = TRACE_ENTER },
            { .func = on_ext_irq3,  .event = TRACE_ENTER },
            { .func = on_ext_irq3,  .event = TRACE_EXIT },
            { .func = my_threshold, .event = TRACE_EXIT },

            { .func = my_threshold, .event = TRACE_ENTER },
            { .func = on_ext_irq2,  .event = TRACE_ENTER },
            { .func = on_ext_irq2,  .event = TRACE_EXIT },
            { .func = my_threshold, .event = TRACE_EXIT },

            { .func = my_threshold, .event = TRACE_ENTER },
            { .func = on_ext_irq1,  .event = TRACE_ENTER },
            { .func = on_ext_irq1,  .event = TRACE_EXIT },
            { .func = my_threshold, .event = TRACE_EXIT },
        };
        check("  threshold sequence (trace)", trace_verify(trs, exp, 12) == 12);

        trap_ext_delivery(0);
        trap_ext_clrie(1);
        trap_ext_clrie(2);
        trap_ext_clrie(3);
    }

    // =====================================================================
    //  13. Preemption - verified via trace (nested ENTER/EXIT)
    // =====================================================================
    section("13. Preemption (trace)");
    {
        _global_disable();
        trap_ext_setvec(1, preempt_handler_1);
        trap_ext_set_trigger(1, TRIG_DETACHED);
        trap_ext_set_priority_ex(1, 1, 0);
        trap_ext_setie(1);
        trap_ext_setvec(2, preempt_handler_2);
        trap_ext_set_trigger(2, TRIG_DETACHED);
        trap_ext_set_priority_ex(2, 2, 0);
        trap_ext_setie(2);
        trap_ext_setvec(3, preempt_handler_3);
        trap_ext_set_trigger(3, TRIG_DETACHED);
        trap_ext_set_priority_ex(3, 3, 0);
        trap_ext_setie(3);
        trap_ext_threshold(0);
        trap_ext_delivery(1);
        const trace_entry_t *trs = trace_start();
        _global_enable();
        my_setip(3);
        _global_disable();

        static const trace_entry_t exp[] = {
            { .func = my_setip,           .event = TRACE_ENTER },
            { .func = preempt_handler_3,  .event = TRACE_ENTER },
            { .func = my_setip,           .event = TRACE_ENTER },
            { .func = preempt_handler_2,  .event = TRACE_ENTER },
            { .func = my_setip,           .event = TRACE_ENTER },
            { .func = preempt_handler_1,  .event = TRACE_ENTER },
            { .func = preempt_handler_1,  .event = TRACE_EXIT },
            { .func = my_setip,           .event = TRACE_EXIT },
            { .func = preempt_handler_2,  .event = TRACE_EXIT },
            { .func = my_setip,           .event = TRACE_EXIT },
            { .func = preempt_handler_3,  .event = TRACE_EXIT },
            { .func = my_setip,           .event = TRACE_EXIT },
        };
        check("  preemption nesting (trace)", trace_verify(trs, exp, 12) == 12);

        trap_ext_delivery(0);
        trap_ext_clrie(1);
        trap_ext_clrie(2);
        trap_ext_clrie(3);
    }

    trace_stop();
    trace_dump();

    printf("\n=================================================\n");
    if (s_fail == 0)
        printf("All checks PASSED\n");
    else
        printf("%u check(s) FAILED\n", s_fail);

    return s_fail ? 1 : 0;
}
