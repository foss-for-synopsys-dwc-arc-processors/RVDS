/// @file   main.c
/// @brief  irq1x - nested vectored + lowest-level chained interrupt scenarios

#include "platform.h"

static unsigned s_fail;

static void check(const char *label, int cond)
{
    printf("  %-60s %s\n", label, cond ? "PASS" : "FAIL");
    if (!cond)
        s_fail++;
}

static void section(const char *title)
{
    printf("\n%s\n", title);
}

static void __attribute__((noinline)) my_setip(unsigned iid)
{
    trap_ext_setip(iid);
}

static void __attribute__((noinline)) fire_ecall(void)
{
    asm volatile("ecall" ::: "memory");
}

static void EXCEPTION_TRAP_HANDLER on_ecall(void)
{
    __asm__ volatile(
        "csrr t0, mepc\n"
        "addi t0, t0, 4\n"
        "csrw mepc, t0\n"
        ::: "t0");
}

// -- high-priority vectored handlers (levels 0..6) ----------------------------

static void NESTED_VECTORED_TRAP_HANDLER vect_h1(void)
{
    nested_vectored_csr_t nest;

    NESTED_VECTORED_PROLOGUE(nest);
    NESTED_VECTORED_EPILOGUE(nest);
}

static void NESTED_VECTORED_TRAP_HANDLER vect_h2(void)
{
    nested_vectored_csr_t nest;

    NESTED_VECTORED_PROLOGUE(nest);
    my_setip(1);
    NESTED_VECTORED_EPILOGUE(nest);
}

static void NESTED_VECTORED_TRAP_HANDLER vect_h3(void)
{
    nested_vectored_csr_t nest;

    NESTED_VECTORED_PROLOGUE(nest);
    my_setip(2);
    NESTED_VECTORED_EPILOGUE(nest);
}

static void NESTED_VECTORED_TRAP_HANDLER vect_high(void)
{
    nested_vectored_csr_t nest;

    NESTED_VECTORED_PROLOGUE(nest);
    NESTED_VECTORED_EPILOGUE(nest);
}

// -- low-priority chained handlers (level (1<<UCLIC_LLEN)-1) ------------------

static void CHAINED_TRAP_HANDLER chain_h1(trap_frame_t *frame)
{
    (void)frame;
}

static void CHAINED_TRAP_HANDLER chain_h2(trap_frame_t *frame)
{
    (void)frame;
}

static void CHAINED_TRAP_HANDLER chain_h3(trap_frame_t *frame)
{
    (void)frame;
}

static void CHAINED_TRAP_HANDLER chain_h4(trap_frame_t *frame)
{
    (void)frame;
}

static void CHAINED_TRAP_HANDLER chain_preempt(trap_frame_t *frame)
{
    (void)frame;
    my_setip(1);
}

static void setup_common(void)
{
    trap_init(3);
    trap_ext_threshold(0);
    trap_ext_delivery(1);
}

static void teardown_sources(unsigned count, const unsigned *iids)
{
    unsigned i;

    for (i = 0; i < count; i++)
        trap_ext_clrie(iids[i]);
}

int main(void)
{
    printf("\nirq1x — nested vectored + chained interrupts\n");
    printf("============================================\n");

    trace_start();

    // =====================================================================
    //  scenario#1: vectored only (vectored preempts vectored)
    // =====================================================================
    section("scenario#1: vectored preemption (trace)");
    {
        static const unsigned iids[] = {1, 2, 3};

        setup_common();
        _global_disable();

        static const trap_cfg_t cfg_h1 = { .handler=vect_h1, .opts={ .smode=TRIG_DETACHED, .level=1, .iprio=0, .ie=1, }, };
        static const trap_cfg_t cfg_h2 = { .handler=vect_h2, .opts={ .smode=TRIG_DETACHED, .level=2, .iprio=0, .ie=1, }, };
        static const trap_cfg_t cfg_h3 = { .handler=vect_h3, .opts={ .smode=TRIG_DETACHED, .level=3, .iprio=0, .ie=1, }, };
        trap_ext_config(1, &cfg_h1);
        trap_ext_config(2, &cfg_h2);
        trap_ext_config(3, &cfg_h3);

        const trace_entry_t *trs = trace_start();
        _global_enable();
        my_setip(3);
        _global_disable();

        static const trace_entry_t exp[] = {
            { .func = my_setip,  .event = TRACE_ENTER },
            { .func = vect_h3,   .event = TRACE_ENTER },
            { .func = my_setip,  .event = TRACE_ENTER },
            { .func = vect_h2,   .event = TRACE_ENTER },
            { .func = my_setip,  .event = TRACE_ENTER },
            { .func = vect_h1,   .event = TRACE_ENTER },
            { .func = vect_h1,   .event = TRACE_EXIT },
            { .func = my_setip,  .event = TRACE_EXIT },
            { .func = vect_h2,   .event = TRACE_EXIT },
            { .func = my_setip,  .event = TRACE_EXIT },
            { .func = vect_h3,   .event = TRACE_EXIT },
            { .func = my_setip,  .event = TRACE_EXIT },
        };
        check("  vectored preemption nesting", trace_verify(trs, exp, 12) == 12);

        teardown_sources(3, iids);
        trap_ext_delivery(0);
    }

    // =====================================================================
    //  scenario#2: chained only (same level, no preemption)
    // =====================================================================
    section("scenario#2: chained sequence (trace)");
    {
        static const unsigned iids[] = {1, 2, 3};

        setup_common();
        _global_disable();

        static const trap_cfg_t cfg_h1 = { .handler=chain_h1, .opts={ .smode=TRIG_DETACHED, .iprio=0, .ie=1, }, };
        static const trap_cfg_t cfg_h2 = { .handler=chain_h2, .opts={ .smode=TRIG_DETACHED, .iprio=1, .ie=1, }, };
        static const trap_cfg_t cfg_h3 = { .handler=chain_h3, .opts={ .smode=TRIG_DETACHED, .iprio=2, .ie=1, }, };
        trap_chain_config(1, &cfg_h1);
        trap_chain_config(2, &cfg_h2);
        trap_chain_config(3, &cfg_h3);

        trap_ext_setip(1);
        trap_ext_setip(2);
        trap_ext_setip(3);

        const trace_entry_t *trs = trace_start();
        _global_enable();
        _global_disable();

        static const trace_entry_t exp[] = {
            { .func = chain_h1, .event = TRACE_ENTER },
            { .func = chain_h1, .event = TRACE_EXIT },
            { .func = chain_h2, .event = TRACE_ENTER },
            { .func = chain_h2, .event = TRACE_EXIT },
            { .func = chain_h3, .event = TRACE_ENTER },
            { .func = chain_h3, .event = TRACE_EXIT },
        };
        check("  chained priority order", trace_verify(trs, exp, 6) == 6);

        teardown_sources(3, iids);
        trap_ext_delivery(0);
    }

    // =====================================================================
    //  scenario#3a: mixed - vectored preemption only
    // =====================================================================
    section("scenario#3a: mixed vectored preemption (trace)");
    {
        static const unsigned iids[] = {1, 2};

        setup_common();
        _global_disable();

        static const trap_cfg_t cfg_h1 = { .handler=vect_h1, .opts={ .smode=TRIG_DETACHED, .level=1, .iprio=0, .ie=1, }, };
        static const trap_cfg_t cfg_h2 = { .handler=vect_h2, .opts={ .smode=TRIG_DETACHED, .level=2, .iprio=0, .ie=1, }, };
        trap_ext_config(1, &cfg_h1);
        trap_ext_config(2, &cfg_h2);

        const trace_entry_t *trs = trace_start();
        _global_enable();
        my_setip(2);
        _global_disable();

        static const trace_entry_t exp[] = {
            { .func = my_setip, .event = TRACE_ENTER },
            { .func = vect_h2,  .event = TRACE_ENTER },
            { .func = my_setip, .event = TRACE_ENTER },
            { .func = vect_h1,  .event = TRACE_ENTER },
            { .func = vect_h1,  .event = TRACE_EXIT },
            { .func = my_setip, .event = TRACE_EXIT },
            { .func = vect_h2,  .event = TRACE_EXIT },
            { .func = my_setip, .event = TRACE_EXIT },
        };
        check("  mixed vectored preemption", trace_verify(trs, exp, 8) == 8);

        teardown_sources(2, iids);
        trap_ext_delivery(0);
    }

    // =====================================================================
    //  scenario#3b: mixed - chained sequence only
    // =====================================================================
    section("scenario#3b: mixed chained sequence (trace)");
    {
        static const unsigned iids[] = {3, 4};

        setup_common();
        _global_disable();

        static const trap_cfg_t cfg_h3 = { .handler=chain_h3, .opts={ .smode=TRIG_DETACHED, .iprio=0, .ie=1, }, };
        static const trap_cfg_t cfg_h4 = { .handler=chain_h4, .opts={ .smode=TRIG_DETACHED, .iprio=1, .ie=1, }, };
        trap_chain_config(3, &cfg_h3);
        trap_chain_config(4, &cfg_h4);

        trap_ext_setip(3);
        trap_ext_setip(4);

        const trace_entry_t *trs = trace_start();
        _global_enable();
        _global_disable();

        static const trace_entry_t exp[] = {
            { .func = chain_h3, .event = TRACE_ENTER },
            { .func = chain_h3, .event = TRACE_EXIT },
            { .func = chain_h4, .event = TRACE_ENTER },
            { .func = chain_h4, .event = TRACE_EXIT },
        };
        check("  mixed chained sequence", trace_verify(trs, exp, 4) == 4);

        teardown_sources(2, iids);
        trap_ext_delivery(0);
    }

    // =====================================================================
    //  scenario#3c: vectored preempts chained
    // =====================================================================
    section("scenario#3c: vectored preempts chained (trace)");
    {
        static const unsigned iids[] = {1, 3};

        setup_common();
        _global_disable();

        static const trap_cfg_t cfg_high = { .handler=vect_high, .opts={ .smode=TRIG_DETACHED, .level=1, .iprio=0, .ie=1, }, };
        static const trap_cfg_t cfg_preempt = { .handler=chain_preempt, .opts={ .smode=TRIG_DETACHED, .iprio=0, .ie=1, }, };
        trap_ext_config(1, &cfg_high);
        trap_chain_config(3, &cfg_preempt);

        const trace_entry_t *trs = trace_start();
        _global_enable();
        my_setip(3);
        _global_disable();

        static const trace_entry_t exp[] = {
            { .func = my_setip,       .event = TRACE_ENTER },
            { .func = chain_preempt,  .event = TRACE_ENTER },
            { .func = my_setip,       .event = TRACE_ENTER },
            { .func = vect_high,      .event = TRACE_ENTER },
            { .func = vect_high,      .event = TRACE_EXIT },
            { .func = my_setip,       .event = TRACE_EXIT },
            { .func = chain_preempt,  .event = TRACE_EXIT },
            { .func = my_setip,       .event = TRACE_EXIT },
        };
        check("  vectored preempts chained", trace_verify(trs, exp, 8) == 8);

        teardown_sources(2, iids);
        trap_ext_delivery(0);
    }

    // =====================================================================
    //  scenario#4: ecall exception dispatch
    // =====================================================================
    section("scenario#4: ecall exception dispatch (trace)");
    {
        setup_common();

        static const trap_cfg_t cfg_ecall = { .handler=on_ecall, };
        trap_exc_config(11, &cfg_ecall);

        const trace_entry_t *trs = trace_start();
        fire_ecall();

        static const trace_entry_t exp[] = {
            { .func = fire_ecall, .event = TRACE_ENTER },
            { .func = on_ecall,   .event = TRACE_ENTER },
            { .func = on_ecall,   .event = TRACE_EXIT },
            { .func = fire_ecall, .event = TRACE_EXIT },
        };
        check("  ecall dispatches to exc handler (trace)",
              trace_verify(trs, exp, 4) == 4);
    }

    trace_stop();
    trace_dump();

    printf("\n============================================\n");
    if (s_fail == 0)
        printf("All checks PASSED\n");
    else
        printf("%u check(s) FAILED\n", s_fail);

    return s_fail ? 1 : 0;
}
