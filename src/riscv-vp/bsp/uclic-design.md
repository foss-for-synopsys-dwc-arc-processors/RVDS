# uCLIC Trap API — Shared Design

## 1. Mode Summary

The shared `bsp/uclic.c` + `bsp/trap.h` implementation supports four mtvec modes:

| Mode             | `mtvec.MODE` | MIE in handler | Nesting | idelivery | compli     |
|------------------|-------------|----------------|---------|-----------|------------|
| Direct           | `2'b00`     | Off            | No      | Unused    | RO zero    |
| Vectored         | `2'b01`     | Off            | No      | Optional  | Claim only |
| Nested Direct    | `2'b10`     | On (manual)    | Yes     | Required  | Claim/compl |
| Nested Vectored  | `2'b11`     | On (manual)    | Yes     | Required  | Claim/compl |

All modes trap with **MIE = 0** — hardware clears the global interrupt enable on every trap entry. Nested modes do not re-enable interrupts automatically; trap entry or the handler prologue may set MIE **after** critical trap context (at minimum `mepc`, and typically `mstatus`) is saved to the stack or another reserved location. That window enables preemption by higher-priority interrupts. Before restoring critical context, MIE must be cleared again so `mepc` (and related state) can be recovered safely. The size of the critical context is a trade-off: a **smaller** context shortens the window that blocks higher-priority preemption, but offers less benefit from **chaining** — handling another interrupt at the same or lower level cannot reuse a previously saved frame and must save context again. A **larger** context blocks higher-priority interrupts longer, but improves context utilization when multiple interrupts are handled in sequence without repeating full save/restore.

Mode-dependent API behavior is selected at runtime by reading `mtvec` CSR (low 2 bits).

### Direct mode (irq00)
- Shared trap entry for all interrupts and exceptions
- No hardware vectoring, no nesting
- MIE cleared by hardware on trap; handler runs with MIE off; `mret` restores from MPIE. Enabling MIE in the handler is unsafe — without nested-mode hardware threshold, a lower-priority interrupt could preempt the current handler
- `compli` is read-only zero with no side effects
- All major interrupts (1,3,5,7,9,11) access mie/mip CSRs directly

### Vectored mode (irq01)
- Hardware vectors to `irq_vector_tab[cause]` at SRAM base `0x00000000`
- Table entries are encoded JAL instructions (not function pointers)
- `mtvec = &irq_vector_tab | 1`; `mscratch = UCLIC_IDC` for external claim
- Reserved slots: `[0] = exc_proxy`, `[11] = ext_proxy` (app-provided assembly)
- Exception dispatch: `exc_proxy` → `exc_vector_tab[code]` (also JAL table)
- External dispatch: `ext_proxy` reads `claimi`, jumps to `irq_vector_tab[iid]`
- Handlers use `vectored_handler_t` / `VECTORED_TRAP_HANDLER` (`__attribute__((interrupt))`; no trap frame from dispatch). GCC saves and restores handler context based on actual register usage only. With no preemption assumed, critical return state (`mepc`, `mstatus`) remains in hardware CSRs — the prologue does not copy them to the stack; `mret` uses the hardware values unchanged
- MIE must stay off in the handler (see §1); enabling interrupts in non-nested modes is unsafe — without the uCLIC hardware preemption threshold, a lower-priority interrupt could preempt the current handler
- Major/external vector registration via `trap_*_setvec()` encodes JALs; slot 11 is reserved
- `trap_maj_setie/setip/...` use mie/mip CSRs (not nested uCLIC redirect)

### Nested Direct mode (irq10)
- Shared trap entry for all interrupts and exceptions
- No hardware vectoring, but hardware supports nesting
- Trap entry saves critical context, then may set MIE manually (e.g. `csrsi mstatus, 8` in `trap10.S`) so higher-priority interrupts can preempt during the handler; the uCLIC hardware threshold blocks lower-priority preemption (priority inversion)
- `idelivery.enable = 1` and `idelivery.llen` set in `trap_init`
- `compli` performs interrupt completion acknowledge
- Major interrupts (1,3,5,7) redirect through uCLIC setipnum/clripnum/setienum/clrienum; majors 9,11 remain in mie/mip (RO bits)
- `ithreshold` gates interrupt delivery by priority level

### Nested Vectored mode (irq11)
- Hardware vectors to `irq_vector_tab[iid]` at SRAM base `0x00000000`
- Table entries are **function pointers** (not JAL encodings)
- `mtvec = &irq_vector_tab | 3`; joined table for major + external interrupts
- Reserved slot: `[0] = exc_proxy` only (no `ext_proxy` — HW claim + vector by IID)
- Exception dispatch: `exc_proxy` → `exc_vector_tab[code]` (pointer table)
- Handlers use `NESTED_VECTORED_TRAP_HANDLER` (target: `__attribute__((interrupt("nested_vectored")))`; currently aliased to plain `interrupt` in `trap.h` until GCC support lands; no trap frame from dispatch). The generated **prologue** matches vectored mode — save GPRs the handler actually uses — and additionally spills critical state (`mepc`, `mstatus`) before enabling MIE. The generated **epilogue** disables interrupts, restores GPRs and critical context, then executes `mret` (which re-enables interrupts from the recovered `mstatus`). While MIE is on, the uCLIC hardware preemption threshold (same as nested direct) blocks lower-priority preemption
- `trap_maj_setie/setip/...` redirect through uCLIC (same as nested direct)

## 2. Hardware Register Map

### 2.1 CLINT (base `0x02000000`)

| Address      | Register    | Access | Description                          |
|-------------|-------------|--------|--------------------------------------|
| `0x02000000`| `MSIP`      | RW     | M-software interrupt pending (bit 0) |
| `0x02004000`| `MTIME_CMP` | RW     | M-mode timer compare (64-bit)        |
| `0x0200BFF8`| `MTIME_LO`  | RO     | Timer low 32 bits                    |
| `0x0200BFFC`| `MTIME_HI`  | RO     | Timer high 32 bits                   |

### 2.2 uCLIC M-Domain configuration (base `0x40000000`)

| Address      | Register      | Access | Description                          |
|-------------|---------------|--------|--------------------------------------|
| `0x40000000`| `domaincfg`   | RW     | Domain config (IE = bit 8)          |
| `0x40000004`| `sourcecfg1`  | RW     | External source #1 config           |
| `0x40000008`| `sourcecfg2`  | RW     | External source #2 config           |
| ...         | ...           | ...    | ...                                 |
| `0x40001CDC`| `setipnum`    | W      | Set interrupt pending by IID        |
| `0x40001DDC`| `clripnum`    | W      | Clear interrupt pending by IID      |
| `0x40001EDC`| `setienum`    | W      | Set interrupt enable by IID         |
| `0x40001FDC`| `clrienum`    | W      | Clear interrupt enable by IID       |

### 2.3 uCLIC IDC (base `0x40004000`)

| Address      | Register  | Access | Description                          |
|-------------|-----------|--------|--------------------------------------|
| `0x40004000`| idelivery | RW     | IDC delivery enable (bit 0)         |
| `0x40004008`| ithreshold| RW     | IDC priority threshold              |
| `0x40004010`| compli    | RW     | Interrupt complete (RO zero in legacy) |
| `0x40004014`| iforce    | RW     | Force external interrupt (debug)    |
| `0x40004018`| topi      | RW     | Top priority pending IID            |
| `0x4000401C`| claimi    | RW     | Claim top pending interrupt         |

> **Note:** At IDC base `0x40004000`, read returns `idelivery`, write acts as `setipnum`.  
> At `0x40004008`, read returns `ithreshold`, write acts as `setienum`.  
> Global-config-space aliases also exist at `0x40001CDC` (setipnum), `0x40001DDC` (clripnum),  
> `0x40001EDC` (setienum), `0x40001FDC` (clrienum) — the code uses these global aliases.

## 3. Trap Frame Structure

Assembly saves select GPRs and three CSRs. Only caller-saved registers are preserved (ra, t0–t6, a0–a7). The `sp` field at offset +4 is not written by the assembly — it serves as padding so that CSR fields align at +68. Callee-saved registers (s0–s11, gp, tp) are not saved — handlers must preserve them if used.

```c
typedef struct trap_frame {
    uint32_t ra;         // +0   x1
    uint32_t sp;         // +4   x2
    uint32_t t0;         // +8   x5
    uint32_t t1;         // +12  x6
    uint32_t t2;         // +16  x7
    uint32_t t3;         // +20  x28
    uint32_t t4;         // +24  x29
    uint32_t t5;         // +28  x30
    uint32_t t6;         // +32  x31
    uint32_t a0;         // +36  x10
    uint32_t a1;         // +40  x11
    uint32_t a2;         // +44  x12
    uint32_t a3;         // +48  x13
    uint32_t a4;         // +52  x14
    uint32_t a5;         // +56  x15
    uint32_t a6;         // +60  x16
    uint32_t a7;         // +64  x17
    uint32_t mcause;     // +68
    uint32_t mstatus;    // +72
    uint32_t mepc;       // +76
} trap_frame_t;
```

## 4. Triple Vector Table Dispatch

### 4.1 Tables

| Table                  | Index | Entry size | Registered from |
|------------------------|-------|-----------|-----------------|
| `s_exc_table[16]`      | exception code | `trap_handler_t` | `trap_exc_setvec()` |
| `irq_vector_tab[256]`  | MCAUSE code or uCLIC IID | `trap_handler_t` | `trap_irq_setvec()` (`trap_ext_setvec` / `trap_maj_setvec` are aliases; not in public API) |

All callbacks share the same signature:

```c
typedef void (*trap_handler_t)(trap_frame_t *frame);
```

The `frame` argument points to the `trap_frame_t` on the stack. Handlers can inspect saved registers, `mcause`, `mepc`, etc. for debug.

### 4.2 Dispatch Flow (assembly in trap.S / trap10.S)

**Direct mode (trap.S):**

```
trap_entry
  ├── allocate 80-byte frame on stack
  ├── save {ra, t0..t6, a0..a7}, mcause, mstatus, mepc
  ├── a0 = frame pointer
  ├── read mcause
  ├── if bgez (exception):      exc_dispatch  → s_exc_table[code]
  ├── if == 11 (M-external):    ext_dispatch  → claimi → s_ext_table[iid]
  └── else (major interrupt):   maj_dispatch  → s_major_table[code]
  └── handler ret → restore, mret
```

Dispatch features:
- `mcause << 2` discards the interrupt bit (bit 31 shifts out)
- External IID table offset: assembly reads claimi raw register and `srli t0, t0, 14` — assumes the simulator returns IID in bits [24:16] (shift by 14 yields `iid * 4`)
- Handler `jalr ra, t1, 0` with `ret` returns to restore sequence
- No C glue function — dispatch is entirely in assembly

**Nested Direct mode (trap10.S):**

```
trap_entry
  ├── allocate frame, save GPRs + CSRs (critical context)
  ├── set MIE (manual) — enables preemption during handler
  ├── claimi/compli loop (nested delivery)
  ├── ext_dispatch with TOPI-based priority ordering
  ├── clear MIE before restoring critical context
  └── restore, mret
```

The nested dispatcher uses a claimi/compli handshake loop to chain **same or lower**-priority pending interrupts after the current handler completes. A **higher**-priority interrupt preempts immediately (trap re-entry while MIE is on) — it is not discovered by polling the loop.

## 5. API Reference (`bsp/trap.h`)

### 5.1 Framework

```c
void trap_init(unsigned mode);
```

`trap_init` does:

| Step | Direct (mode=0) | Vectored (mode=1) | Nested Direct (mode=2) | Nested Vectored (mode=3) |
|------|-----------------|-------------------|------------------------|--------------------------|
| 1    | `mtvec = &trap_entry` | `mtvec = &irq_vector_tab \| 1` | `mtvec = &trap_entry \| 2` | `mtvec = &irq_vector_tab \| 3` |
| 2    | `domaincfg.IE = 1` | `domaincfg.IE = 1` | `domaincfg.IE = 1` | `domaincfg.IE = 1` |
| 3    | — | `mscratch = UCLIC_IDC` | `idelivery.enable = 1` | `idelivery.enable = 1` |
| 4    | — | reserved vectors `[0]`, `[11]` | `idelivery.llen = UCLIC_LLEN` | `idelivery.llen = UCLIC_LLEN` |
| 5    | — | — | `mie.MEIE = 1` | `irq_vector_tab[0] = exc_proxy`, `mie.MEIE = 1` |

Mode 3 table entries are function pointers; slot 0 is `exc_proxy` (app assembly). External interrupts vector directly by IID — no `ext_proxy`.

### 5.2 Type: `trap_cfg_t`

```c
typedef struct {
    trap_handler_t handler;   // NULL = keep current entry
    uclic_sourcecfg_t opts;   // all-zero = keep current settings
} trap_cfg_t;
```

`opts` is an alias of `uclic_sourcecfg_t` (the hardware sourcecfg register layout with `ie`, `ip`, `smode`, `deleg`, `level`, `iprio` fields). Used for cumulative configuration in `trap_{exc,maj,ext}_config()`.

### 5.3 Exception Table

```c
void trap_exc_setvec(unsigned code, trap_handler_t fn);
void trap_exc_config(unsigned code, const trap_cfg_t *cfg);
```

Register or configure an exception handler indexed by MCAUSE exception code.

### 5.4 Major Interrupts

```c
void trap_maj_setvec(unsigned id, trap_handler_t fn);
void trap_maj_setie(unsigned id);
void trap_maj_clrie(unsigned id);
void trap_maj_setip(unsigned id);
void trap_maj_clrip(unsigned id);
void trap_maj_config(unsigned id, const trap_cfg_t *cfg);
```

In Direct mode, these access mie/mip CSRs directly (for IDs 1,3,5,7,9,11). In Nested Direct mode, they redirect through uCLIC setipnum/clripnum/setienum/clrienum.

### 5.5 External Interrupts

```c
void trap_ext_setvec(unsigned iid, trap_handler_t fn);
void trap_ext_set_trigger(unsigned iid, trig_mode_t mode);
void trap_ext_set_priority(unsigned iid, unsigned priority);
void trap_ext_setie(unsigned iid);
void trap_ext_clrie(unsigned iid);
void trap_ext_setip(unsigned iid);
void trap_ext_clrip(unsigned iid);
void trap_ext_delivery(unsigned enable);
void trap_ext_threshold(uint32_t threshold);
void trap_ext_config(unsigned iid, const trap_cfg_t *cfg);
unsigned trap_ext_preempt_bits(void);
void trap_ext_set_priority_ex(unsigned iid, unsigned level, unsigned priority);
void trap_chain_setvec(unsigned iid, chain_handler_t handler);
void trap_chain_set_priority(unsigned iid, unsigned priority);
void trap_chain_config(unsigned iid, const trap_cfg_t *cfg);
```

| Function | Purpose |
|----------|---------|
| `trap_ext_setvec` | Register handler in `s_ext_table[iid]` |
| `trap_ext_set_trigger` | Write sourcecfg.smode (trigger mode) |
| `trap_ext_set_priority` | Write sourcecfg.iprio (intra-level priority) |
| `trap_ext_setie` | Set enable via setienum CSR |
| `trap_ext_clrie` | Clear enable via clrienum CSR |
| `trap_ext_setip` | Set pending via setipnum CSR |
| `trap_ext_clrip` | Clear pending via clripnum CSR |
| `trap_ext_delivery` | Toggle domaincfg.IE + idelivery.enable + mie.MEIE |
| `trap_ext_threshold` | Write ithreshold register |
| `trap_ext_config` | Full round-trip (clrie, setvec, sourcecfg.raw write, setie) |
| `trap_ext_preempt_bits` | Return `UCLIC_LLEN` (number of preemption level bits) |
| `trap_ext_set_priority_ex` | Write sourcecfg.level + iprio (LLEN-aware) |
| `trap_chain_setvec` | Level-1 `chain_proxy` + level-2 `chain_vector_tab[iid]` |
| `trap_chain_set_priority` | Max preemption level + iprio + level-1 `chain_proxy` |
| `trap_chain_config` | Like `trap_ext_config` but forces `level = (1<<LLEN)-1` |
| `trap_chain_set_trigger` et al. | Weak aliases of corresponding `trap_ext_*` |

`chain_proxy` is a weak stub in `bsp/trap.S`; apps using chained interrupts provide a strong definition (e.g. `irq1x/trap1x.S`).


### 6.1 Trigger

| Source         | MCAUSE | Trigger mechanism                                     |
|----------------|--------|-------------------------------------------------------|
| M-timer        | 7      | Write `MTIME_CMP <= MTIME` (use `MTIME + DELAY`)      |
| M-software     | 3      | Write `1` to `MSIP @ 0x02000000`                     |
| S-timer        | 5      | Same `MTIME_CMP` condition as M-timer (shared timer)  |
| S-software     | 1      | `csrs mip, 2` (set MIP.SSIP bit 1)                   |
| External (IID) | 11     | Write IID to `setipnum @ 0x40001CDC`                 |

### 6.2 Clear

| Source         | Clear mechanism                                        |
|----------------|--------------------------------------------------------|
| M-timer        | Write `0xFFFFFFFF` to `MTIME_CMP` (or new value > MTIME)|
| M-software     | Write `0` to `MSIP @ 0x02000000`                      |
| S-timer        | Same as M-timer (shared timer)                        |
| S-software     | `csrc mip, 2` (clear MIP.SSIP bit 1)                  |
| External (IID) | claimi read auto-clears pending; compli in nested mode |

## 7. Preemption Level Model

The preemption level model is built on an 8-bit **composite priority** stored in the `sourcecfg[n].IPRIO` field (bits [23:16]). It determines both arbitration (which pending interrupt fires first) and threshold gating.

### 7.1 IPRIO Bit Layout

```
IPRIO[7:0] = {level[LLEN-1:0], iprio[7-LLEN:0]}
```

| `UCLIC_LLEN` | Level bits | Intra-level bits | IPRIO byte formula        |
|---------------|------------|------------------|----------------------------|
| 0             | none       | IPRIO[7:0]       | `iprio`                    |
| 3             | IPRIO[7:5] | IPRIO[4:0]       | `(level << 5) \| iprio`    |
| N             | IPRIO[N-1:0] as MSB of byte | rest as LSB | `(level << (8-N)) \| iprio` |

The number of level bits is given by `UCLIC_LLEN` (retrieved at runtime via `trap_ext_preempt_bits()`).

### 7.2 Arbitration Rule

When multiple interrupts are pending, **the smallest IPRIO (composite) value wins arbitration**.

- Lower `iprio` value → higher urgency within the same level
- Lower `level` value → higher preemption urgency (can preempt deeper)
- Tie-breaker: if two sources have identical IPRIO, the smallest IID wins

*Confirmed from test behavior:*
- Test #11 (no level, LLEN=3): src3(composite=1) fires before src2(2) before src1(3).
- Test #13: level=1 src1 (composite=32) is "highest urgency" and preempts deepest; level=3 src3 (composite=96) is "lowest urgency".

### 7.3 Threshold Gating

The `ithreshold` register (IDC offset `0x40004008`, field `threshold[7:0]`) gates interrupt delivery:

| Condition | Behavior |
|-----------|----------|
| `composite < threshold` | Interrupt is eligible to fire |
| `composite ≥ threshold` | Interrupt is held (not delivered) |
| `threshold == 0` | Gate **disabled** — all pending interrupts are eligible |

*Confirmed from test #12:*
- threshold=1: interrupts with composite=1,2,3 all ≥ 1 → none eligible
- threshold=2: composite=1 < 2 → src3 eligible and fires
- threshold=3: composite=2 < 3 → src2 eligible and fires
- threshold=0: gate disabled → all pending fire

### 7.4 Reserved Values

Per the uCLIC specification, a source whose composite priority is `0` (level=0 and iprio=0) is reserved and never fires through normal arbitration. This source cannot win arbitration (any pending interrupt with composite=0 is skipped by claimi).

### 7.5 API

```c
void trap_ext_set_priority(unsigned iid, unsigned priority);
void trap_ext_set_priority_ex(unsigned iid, unsigned level, unsigned priority);
void trap_ext_threshold(uint32_t threshold);
unsigned trap_ext_preempt_bits(void);
```

- `trap_ext_set_priority` writes only the iprio field (level unchanged, 0 if `UCLIC_LLEN=0`)
- `trap_ext_set_priority_ex` writes both level and iprio (only iprio when `UCLIC_LLEN=0`)
- `trap_ext_threshold` writes the `ithreshold` register
- `trap_ext_preempt_bits` returns `UCLIC_LLEN`

## 8. Error / Fault Handling

- Unregistered trap: `default_handler` prints `mepc`, `mcause`, `mtval` and enters infinite `wfi` loop
- Unregistered major/external interrupt: `default_handler` (all entries initialized to it)
- claimi returns 0: dispatches `s_ext_table[0]` which is `default_handler`
- Table bounds not checked — HW must not generate out-of-range IDs
