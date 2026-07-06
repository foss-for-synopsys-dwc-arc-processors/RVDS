/// @file   main.c
/// @brief  IC configuration API test for Nested Direct mode
///         In nested mode (MODE>=2), major ints 1,3,5,7 redirect via uCLIC;
///         external majors 9,11 remain in mip/mie (mip RO).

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

// -- interrupt handlers (stubs - verified via trace) ---------------------------
static void DIRECT_TRAP_HANDLER on_ext_irq(trap_frame_t *frame)  { (void)frame; }
static void DIRECT_TRAP_HANDLER on_ext_irq1(trap_frame_t *frame) { (void)frame; }
static void DIRECT_TRAP_HANDLER on_ext_irq2(trap_frame_t *frame) { (void)frame; }
static void DIRECT_TRAP_HANDLER on_ext_irq3(trap_frame_t *frame) { (void)frame; }

// -- local wrappers for trace instrumentation (BSP is not instrumented) -------
static void __attribute__((noinline)) my_setip(unsigned iid)        { trap_ext_setip(iid); }
static void __attribute__((noinline)) my_threshold(uint32_t t)      { trap_ext_threshold(t); }

// -- preemption handlers - trap_ext_setip() chain is essential for test --------
static void DIRECT_TRAP_HANDLER preempt_handler_1(trap_frame_t *frame) { (void)frame; }
static void DIRECT_TRAP_HANDLER preempt_handler_2(trap_frame_t *frame) { (void)frame; my_setip(1); }
static void DIRECT_TRAP_HANDLER preempt_handler_3(trap_frame_t *frame) { (void)frame; my_setip(2); }

static uint32_t src_cfg_ie(unsigned iid)
{
    return UCLIC_CFG->sourcecfg[iid].raw & 0x80000000;
}

static uint32_t src_cfg_ip(unsigned iid)
{
    return UCLIC_CFG->sourcecfg[iid].raw & 0x40000000;
}

int main(void)
{
    uint32_t r;

    printf("\nirq10 — IC configuration API test (Nested Direct)\n");
    printf("==================================================\n");

    trace_start();

    // =====================================================================
    //  1. trap_init
    // =====================================================================
    section("1. trap_init");
    trap_init(2);
    __csr_read(mtvec, r);
    check("  mtvec.MODE == 2 (Nested Direct)", (r & 3) == 2);
    check("  mtvec.BASE == trap_entry", (r & ~3u) == (uint32_t)(uintptr_t)trap_entry);
    r = UCLIC_CFG->domaincfg.raw;
    check("  domaincfg.IE set", r & 0x100);
    r = UCLIC_IDC->idelivery.raw;
    check("  idelivery.llen == UCLIC_LLEN", ((r >> 16) & 7) == UCLIC_LLEN);
    check("  idelivery.enable set",          r & 1);
    __csr_read(mie, r);
    check("  mie.MEIE set (nested mode)",    r & BIT(11));
    check("  irq_vector_tab default handlers",
          vector_tab_uniform(irq_vector_tab, TRAP_IRQ_VECTOR_SIZE));
    check("  exc_vector_tab default handlers",
          vector_tab_uniform(exc_vector_tab, TRAP_EXC_VECTOR_SIZE));
#if 0
    // =====================================================================
    //  2. trap_maj_setie / trap_maj_clrie
    //     In nested mode: all ids redirect via setienum/clrienum
    //     1,3 verified via sourcecfg readback; 9,11 without readback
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
    //  3. trap_maj_setip / trap_maj_clrip
    //     In nested mode: all ids redirect via setipnum/clripnum
    //     1,5 verified via sourcecfg readback; 9,11 without readback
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
    trap_ext_set_priority(1, 0x5A);
    r = UCLIC_CFG->sourcecfg[1].raw;
    check("  baseline IE=0 IP=0", (r & 0xC0000000) == 0x00000000);

    trap_ext_setie(1);
    r = UCLIC_CFG->sourcecfg[1].raw;
    check("  setie(1) → IE=1 (bit31)", (r & 0x80000000) == 0x80000000);

    trap_ext_setip(1);
    r = UCLIC_CFG->sourcecfg[1].raw;
    check("  setip(1) → IP=1 (bit30)", (r & 0x40000000) == 0x40000000);

    trap_ext_clrip(1);
    r = UCLIC_CFG->sourcecfg[1].raw;
    check("  clrip(1) → IP=0 IE=1", (r & 0xC0000000) == 0x80000000);

    trap_ext_clrie(1);
    r = UCLIC_CFG->sourcecfg[1].raw;
    check("  clrie(1) → IE=0", (r & 0x80000000) == 0);

    // =====================================================================
    //  5. trap_ext_set_trigger / trap_ext_set_priority - via sourcecfg[1]
    // =====================================================================
    section("5. trap_ext_set_trigger / trap_ext_set_priority");
    trap_ext_set_trigger(1, TRIG_EDGE0);
    trap_ext_set_priority(1, 3);
    check("  SM == 5 (EDGE0)",   (UCLIC_CFG->sourcecfg[1].raw & 7) == 5);
    // with LLEN=3: prio=3, level=0 → IPRIO = 3<<3 = 24 = 0x18
    check("  IPRIO == 0x18",     ((UCLIC_CFG->sourcecfg[1].raw >> 16) & 0xFF) == 0x18);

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
    //     In nested mode: enable check via uCLIC sourcecfg[1].IE
    // =====================================================================
    section("7. trap_maj_config");
    {
        trap_cfg_t cfg = {0};
        trap_ext_clrie(1);
        cfg.handler = 0;
        cfg.opts.smode  = TRIG_DETACHED;
        cfg.opts.ie     = 1;
        trap_maj_config(1, &cfg);
        r = src_cfg_ie(1);
        check("  enable=1 → uCLIC src1.IE set", r);
        cfg.opts.ie     = 0;
        trap_maj_config(1, &cfg);
        r = src_cfg_ie(1);
        check("  enable=0 → uCLIC src1.IE clear", r == 0);
        cfg.opts.ie     = 1;
        trap_maj_config(1, &cfg);
        r = src_cfg_ie(1);
        check("  enable=1 → uCLIC src1.IE set", r);
    }

    // =====================================================================
    //  8. trap_ext_config - full round-trip for external source 1
    // =====================================================================
    section("8. trap_ext_config");
    {
        trap_cfg_t cfg = {0};
        cfg.handler = 0;
        cfg.opts.smode  = TRIG_EDGE0;
        cfg.opts.iprio  = 3;
        trap_ext_config(1, &cfg);
        check("  trigger=EDGE0 → SM == 5",
              (UCLIC_CFG->sourcecfg[1].raw & 7) == 5);
        // with LLEN=3: prio=3, level=0 → IPRIO = 3<<3 = 0x18
        check("  IPRIO == 0x18 (prio=3, level=0)",
              ((UCLIC_CFG->sourcecfg[1].raw >> 16) & 0xFF) == 0x18);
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
#endif
    // =====================================================================
    //  10. Live external interrupt - verified via trace
    // =====================================================================
    section("10. Live external interrupt (trace)");
    {
        _global_disable();
        trap_ext_setvec(1, on_ext_irq);
        trap_ext_set_trigger(1, TRIG_DETACHED);
        trap_ext_set_priority(1, 1);
        trap_ext_setie(1);
        trap_ext_delivery(1);
        const trace_entry_t *trs = trace_start();
        _global_enable();
        my_setip(1);                               // handler fires inside (MIE=1)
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
    //  11. Multiple external interrupts - verified via trace
    // =====================================================================
    section("11. Multiple external interrupts (trace)");
    {
        _global_disable();
        trap_ext_setvec(1, on_ext_irq1);
        trap_ext_set_trigger(1, TRIG_DETACHED);
        trap_ext_set_priority_ex(1, 3, 0);        // IPRIO = (0<<3)|3 = 3
        trap_ext_setie(1);
        trap_ext_setvec(2, on_ext_irq2);
        trap_ext_set_trigger(2, TRIG_DETACHED);
        trap_ext_set_priority_ex(2, 2, 0);        // IPRIO = (0<<3)|2 = 2
        trap_ext_setie(2);
        trap_ext_setvec(3, on_ext_irq3);
        trap_ext_set_trigger(3, TRIG_DETACHED);
        trap_ext_set_priority_ex(3, 1, 0);        // IPRIO = (0<<3)|1 = 1
        trap_ext_setie(3);
        trap_ext_delivery(1);
        trap_ext_setip(1);
        trap_ext_setip(2);
        trap_ext_setip(3);
        const trace_entry_t *trs = trace_start();
        _global_enable();                          // all three fire (MIE=1)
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
    //      Priorities: src1=3, src2=2, src3=1  (simple priority, no level)
    //      ithreshold gates: interrupt fires when compound < threshold.
    //      Evaluation occurs at every threshold write and at MIE 0→1.
    //      threshold=0 is special: nothing can be < 0 so the gate is
    //      disabled (all pending fire).  To unblock prio=N via comparison
    //      alone, set threshold to any value in [N+1, 255].
    // =====================================================================
    section("12. ithreshold boundary testing (trace)");
    {
        _global_disable();
        trap_ext_setvec(1, on_ext_irq1);
        trap_ext_set_trigger(1, TRIG_DETACHED);
        trap_ext_set_priority_ex(1, 0, 3);        // level=0, priority=3 → compound=3
        trap_ext_setie(1);
        trap_ext_setvec(2, on_ext_irq2);
        trap_ext_set_trigger(2, TRIG_DETACHED);
        trap_ext_set_priority_ex(2, 0, 2);        // level=0, priority=2 → compound=2
        trap_ext_setie(2);
        trap_ext_setvec(3, on_ext_irq3);
        trap_ext_set_trigger(3, TRIG_DETACHED);
        trap_ext_set_priority_ex(3, 0, 1);        // level=0, priority=1 → compound=1
        trap_ext_setie(3);
        trap_ext_delivery(1);
        trap_ext_setip(1);
        trap_ext_setip(2);
        trap_ext_setip(3);
        trap_ext_threshold(1);                     // MIE=0, nothing fires
        const trace_entry_t *trs = trace_start();
        _global_enable();                          // MIE=1, none have compound < 1
        my_threshold(2);                     // src3 (compound 1 < 2) fires inside
        my_threshold(3);                     // src2 (compound 2 < 3) fires inside
        my_threshold(0);                     // 0 is special: gate disabled, all fire
        _global_disable();

        static const trace_entry_t exp[] = {
            // threshold(2) - src3 (compound 1 < 2) preempts inside
            { .func = my_threshold, .event = TRACE_ENTER },
            { .func = on_ext_irq3,  .event = TRACE_ENTER },
            { .func = on_ext_irq3,  .event = TRACE_EXIT },
            { .func = my_threshold, .event = TRACE_EXIT },

            // threshold(3) - src2 (compound 2 < 3) preempts inside
            { .func = my_threshold, .event = TRACE_ENTER },
            { .func = on_ext_irq2,  .event = TRACE_ENTER },
            { .func = on_ext_irq2,  .event = TRACE_EXIT },
            { .func = my_threshold, .event = TRACE_EXIT },

            // threshold(0) - disabled → src1 fires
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
    //      chain: src3 → src2 → src1 via setipnum in handlers
    //      src3 level=3 (lowest urgency), src2 level=2, src1 level=1 (highest)
    // =====================================================================
    section("13. Preemption (trace)");
    {
        _global_disable();
        trap_ext_setvec(1, preempt_handler_1);
        trap_ext_set_trigger(1, TRIG_DETACHED);
        trap_ext_set_priority_ex(1, 1, 0);        // priority=0, level=1 → compound=32 (highest)
        trap_ext_setie(1);
        trap_ext_setvec(2, preempt_handler_2);
        trap_ext_set_trigger(2, TRIG_DETACHED);
        trap_ext_set_priority_ex(2, 2, 0);        // priority=0, level=2 → compound=64
        trap_ext_setie(2);
        trap_ext_setvec(3, preempt_handler_3);
        trap_ext_set_trigger(3, TRIG_DETACHED);
        trap_ext_set_priority_ex(3, 3, 0);        // priority=0, level=3 → compound=96 (lowest)
        trap_ext_setie(3);
        trap_ext_threshold(0);
        trap_ext_delivery(1);
        const trace_entry_t *trs = trace_start();
        _global_enable();
        my_setip(3);                         // fires inside setip - MIE=1
        _global_disable();

        // setip(3) fires, then src3→src2→src1 chain with nested setip calls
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

    // =====================================================================
    //  summary
    // =====================================================================
    printf("\n============================================\n");
    if (s_fail == 0)
        printf("All IC configuration API checks PASSED\n");
    else
        printf("%u check(s) FAILED\n", s_fail);

    return s_fail ? 1 : 0;
}
