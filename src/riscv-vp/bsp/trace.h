/// @file   trace.h
/// @brief  Function-call trace using -finstrument-functions

#pragma once

#include <stdint.h>

#define TRACE_BUF_SIZE   1024
#define TRACE_DUMP_PATH  "./trace.csv"

#define TRACE_ENTER 0u
#define TRACE_EXIT  UINT32_MAX   /* 0xFFFFFFFF - distinct from any mcause */

typedef struct {
    void        *func;
    void        *caller;
    uint64_t     timestamp;
    uint32_t     event;   /* ENTER: mcause snapshot (0 = normal call); EXIT: TRACE_EXIT */
} trace_entry_t;

/// Start tracing and return a snapshot pointer (current buffer position).
/// Does NOT clear the buffer - call trace_clear() first if a fresh buffer is needed.
const trace_entry_t *trace_start(void);
void trace_stop(void);
void trace_clear(void);
void trace_print(void);
void trace_dump(void);

/// Scan trace buffer from @p start for expected ENTER/EXIT events in order.
/// @p exp  array of trace_entry_t (only func + event are compared; caller and
///         timestamp are ignored).  event==0 in @p exp matches any ENTER;
///         event==TRACE_EXIT matches EXIT.
/// Returns number of matched events (0..count).
unsigned trace_verify(const trace_entry_t *start,
                      const trace_entry_t *exp,
                      unsigned             count);
