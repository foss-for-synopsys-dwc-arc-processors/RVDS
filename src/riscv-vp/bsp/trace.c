/// @file   trace.c
/// @brief  Instrumentation hooks for -finstrument-functions

#include "trace.h"
#include "stdio.h"

static volatile trace_entry_t trace_buf[TRACE_BUF_SIZE];
static volatile uint32_t      trace_idx    = 0;
static volatile int           trace_enabled = 0;

static uint64_t trace_read_cycle(void) {
    uint32_t cycleh, cycle;
    __asm__ __volatile__(
        "csrr %0, instreth\n\t"
        "csrr %1, instret"
        : "=r" (cycleh), "=r" (cycle)
    );
    return ((uint64_t)cycleh << 32) | (uint64_t)cycle;
}

static int trace_event_match(uint32_t got, uint32_t exp) {
    if (exp == TRACE_EXIT)
        return got == TRACE_EXIT;
    return got != TRACE_EXIT;
}

const trace_entry_t *trace_start(void) {
    trace_enabled = 1;
    return (const trace_entry_t *)&trace_buf[trace_idx];
}

void trace_stop(void) {
    trace_enabled = 0;
}

void trace_clear(void) {
    trace_idx = 0;
}

void __cyg_profile_func_enter(void *func, void *caller) {
    if (!trace_enabled) return;
    uint32_t idx = trace_idx;
    if (idx >= TRACE_BUF_SIZE) return;
    uint32_t mcause;
    __asm__ __volatile__("csrrw %0, mcause, x0" : "=r" (mcause));
    trace_buf[idx].func      = func;
    trace_buf[idx].caller    = caller;
    trace_buf[idx].timestamp = trace_read_cycle();
    trace_buf[idx].event     = mcause;
    trace_idx = idx + 1;
}

void __cyg_profile_func_exit(void *func, void *caller) {
    if (!trace_enabled) return;
    uint32_t idx = trace_idx;
    if (idx >= TRACE_BUF_SIZE) return;
    trace_buf[idx].func      = func;
    trace_buf[idx].caller    = caller;
    trace_buf[idx].timestamp = trace_read_cycle();
    trace_buf[idx].event     = TRACE_EXIT;
    trace_idx = idx + 1;
}

unsigned trace_verify(const trace_entry_t *start,
                      const trace_entry_t *exp,
                      unsigned             count)
{
    const trace_entry_t *end = (const trace_entry_t *)trace_buf + trace_idx;
    if (start + count > end) return 0;
    for (unsigned i = 0; i < count; i++) {
        if (start[i].func != exp[i].func ||
            !trace_event_match(start[i].event, exp[i].event))
            return 0;
    }
    return count;
}

void trace_print(void) {
    uint32_t count = trace_idx;
    if (count == 0) {
        printf("(trace buffer empty)\n");
        return;
    }

    printf("\n=== Function Call Trace ===\n");
    printf("%-4s %-6s %-10s %-10s %-10s %s\n",
           "#", "EVENT", "MCAUSE", "FUNC", "CALLER", "TIMESTAMP");
    printf("---- ------ ---------- ---------- ---------- -----------------\n");

    for (uint32_t i = 0; i < count; i++) {
        const volatile trace_entry_t *e = &trace_buf[i];
        if (e->event == TRACE_EXIT) {
            printf("%-4u EXIT   -          %p %p %llu\n",
                   i, e->func, e->caller,
                   (unsigned long long)e->timestamp);
        } else {
            printf("%-4u ENTER  0x%08x %p %p %llu\n",
                   i, (unsigned)e->event, e->func, e->caller,
                   (unsigned long long)e->timestamp);
        }
    }
    printf("==========================\n");
}

void trace_dump(void) {
    uint32_t count = trace_idx;
    FILE *fp = fopen(TRACE_DUMP_PATH, "w");
    if (!fp) {
        printf("trace_dump: failed to open %s\n", TRACE_DUMP_PATH);
        return;
    }

    fprintf(fp, "index,event,func,caller,timestamp\n");
    for (uint32_t i = 0; i < count; i++) {
        const volatile trace_entry_t *e = &trace_buf[i];
        fprintf(fp, "%u,0x%08x,0x%08x,0x%08x,%llu\n",
                (unsigned)i,
                (unsigned)e->event,
                (unsigned)(uintptr_t)e->func,
                (unsigned)(uintptr_t)e->caller,
                (unsigned long long)e->timestamp);
    }

    fclose(fp);
}
