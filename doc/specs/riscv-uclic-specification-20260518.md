# RISC-V Unified Interrupt Architecture — Micro Core Level Interrupt Controller (uCLIC)

**Authors:** Alexey Khomich, reosdev@gmail.com; Evgenii Paltsev, PaltsevEvgeniy@gmail.com  
**Version:** 0.2.0, 2026-05-10  
**Status:** This document is in development, assuming anything can be changed

## Table of Contents

- [Preface](#preface)
- [1. Motivation](#1-motivation)
- [2. Introduction](#2-introduction)
- [3. Architecture Overview](#3-architecture-overview)
- [4. Register Interface](#4-register-interface)
    - [4.1. Interrupt Handling Mode (xtvec.MODE)](#41-interrupt-handling-mode-xtvecmode)
    - [4.2. External Interrupt Configuration Registers](#42-external-interrupt-configuration-registers)
        - [4.2.1. Interrupt Domain Configuration (domaincfg)](#421-interrupt-domain-configuration-domaincfg)
        - [4.2.2. Interrupt Source Configuration (sourcecfgK)](#422-interrupt-source-configuration-sourcecfgk)
    - [4.3. External Interrupt-Enable and Interrupt-Pending Control Registers](#43-external-interrupt-enable-and-interrupt-pending-control-registers)
    - [4.4. External Interrupt Delivery Control Registers](#44-external-interrupt-delivery-control-registers)
        - [4.4.1. External Interrupt Delivery (idelivery)](#441-external-interrupt-delivery-idelivery)
        - [4.4.2. External Interrupt Force (iforce)](#442-external-interrupt-force-iforce)
        - [4.4.3. External Interrupt Threshold (ithreshold)](#443-external-interrupt-threshold-ithreshold)
        - [4.4.4. External Interrupt Claim (claimi)](#444-external-interrupt-claim-claimi)
        - [4.4.5. External Interrupt Complete (compli)](#445-external-interrupt-complete-compli)
        - [4.4.6. Top Priority Pending Interrupt (topi)](#446-top-priority-pending-interrupt-topi)
- [5. External Nested Vectored Interrupt Extension (Smenvi/Ssenvi)](#5-external-nested-vectored-interrupt-extension-smenvissenvi)
    - [5.1. Interrupt Handling Mode (xtvec.MODE)](#51-interrupt-handling-mode-xtvecmode)
    - [5.2. Interrupt Preemption Levels](#52-interrupt-preemption-levels)
    - [5.3. Interrupt Cause Register (xcause)](#53-interrupt-cause-register-xcause)
    - [5.4. Interrupt Claim and Complete](#54-interrupt-claim-and-complete)
        - [5.4.1. Nested Direct Interrupt Handling Mode](#541-nested-direct-interrupt-handling-mode)
    - [5.5. Interrupt Vector Table](#55-interrupt-vector-table)
        - [5.5.1. Nested Vectored Interrupt Handling Mode](#551-nested-vectored-interrupt-handling-mode)
- [6. Summary of Changes](#6-summary-of-changes)
## Preface

This document presents the proposal for the RISC‑V micro‑Core Level Interrupt Controller (uCLIC)
specification and references the following versions of the RISC‑V ISA modules and non-ISA
extensions.

| Specification | Module | Version | Status |
|---------------|--------|---------|--------|
| RISC-V Privileged ISA | Machine ISA | 1.13 | Draft |
| RISC-V Privileged ISA | Supervisor ISA | 1.12 | Ratified |
| RISC-V Advanced Interrupt Architecture | AIA | 1.0 | Ratified |

### Changes since 0.1.0

- Interrupt chaining in nested modes
- Dedicated interrupt complete register (compli)
- Software late-preemption and tail-chaining
1
## 1. Motivation

- Low-area, low-overhead implementation with no dependencies on extensions other than RISC-V
Privileged ISA.
- Support for single core, M/S/U privileged modes in any combination.
- Flexible number of interrupt sources (any integer in the range 1..1023) and configurable
number of priorities (1..255).
- Real-time interrupt features (nested vectored interrupts).
- AIA APLIC-compatible configuration and control interface with the same programming model.
- Support for existing RTOS software and room for improvements.
- Low resource consumption and software overhead of interrupt handling.

> **NOTE:** Scope is limited to basic use cases assuming that application domain specific
interrupt features can be added by implementations or extensions.
2
## 2. Introduction

{uCLIC} is the external interrupt controller which is topologically close to the AIA APLIC in the
direct delivery mode tied to the processor core. It extends the number of external interrupt sources
to any integer number in the range (1..1023) and supports up to 256 priorities. Coupling the
interrupt controller close to the core makes the interaction predictable in terms of access latency,
and allows taking advantage of real-time interrupt handling features such as interrupt vectors and
preemption. The APLIC direct interrupt delivery mode does not require the core to support
extended features specified by AIA for major and MSI interrupts, which is critical in the case of
limited resources.

> **NOTE:** Even though {uCLIC} has no dependency on RISC-V AIA, it allows the AIA extension
(except support for virtualization) to be implemented if desired.

**Figure 1. RISC-V Unified Interrupt Architecture**

The APLIC-based topology can be extended to multi-core configurations when real-time features
are less important or the design includes a QoS-enabled bus that may guarantee access latency.
Otherwise, it is recommended to use RTIA (the real-time extension of AIA), as it is more efficient
and flexible when there are multiple targets for interrupt signals.
To allow compact implementation, the {uCLIC} functionality is divided into parts that include
mandatory basic functions (external interrupt controller, configurable priorities) and extensions,
such as trap stack pointer management, vectored interrupts, a configurable number of preemption
levels, etc. All extensions are designed to provide full backward compatibility with the base. The list
of extensions described in this document is as follows:

| Extension | Rev | Description |
|-----------|-----|-------------|
| Smuclic/Ssuclic | 0.2.0 | RISC-V M/S-mode micro core local interrupt controller |
| Smenvi/Ssenvi | 0.2.0 | RISC-V M/S-mode external nested vectored interrupts |

The specified extensions provide the bare minimum required to extend the number of interrupt
sources and add basic real-time interrupt features for a single RISC-V hart. This allows efficient
interrupt handling implementation in modern RTOS software requiring low/medium development
efforts.

> **NOTE:** {uCLIC} extension names are temporary and can be changed at any time.
## 3. Architecture Overview

{uCLIC} supports two operating modes: legacy and nested.

In **legacy mode**, {uCLIC} acts as a standard external interrupt controller connected via the major
external interrupt line. All external interrupts share the same entry point. This mode is fully
compliant with RISC-V Privileged ISA at the core side and AIA APLIC at the controller side.

In **nested mode**, all major interrupt sources are redirected through {uCLIC} inputs. {uCLIC} delivers
all interrupts (including major) to the hart and uses configurable interrupt priorities together with
hardware preemption-level threshold to support interrupt nesting.

**Figure 2. {uCLIC} Operating Modes**
## 4. Register Interface

{uCLIC} has a configuration and control interface in 32-bit MMIO registers implementing a subset
of the AIA APLIC configuration and control interface, allowing a maximum of two domains for
Machine and Supervisor modes respectively. Each domain may include:

- 1 domain configuration register.
- Up to 1023 source configuration registers.
- 4 interrupt pending and enable control registers.
- 5 interrupt delivery control registers.

> **NOTE:** It is the software's responsibility to control access to the interrupt domain if
required. For example, M-mode (e)PMP can be used to restrict S-mode and U-mode
access to the M-mode domain address space.

> **NOTE:** Indirect CSRs can be used as an alternative to the memory-mapped register
interface. This can be specified as a future {uCLIC} extension. However, there is
little benefit to using iCSRs as there are no CSR-specific operations required to
configure and control {uCLIC}.
### 4.1. Interrupt Handling Mode (xtvec.MODE)

In the legacy operating modes, {uCLIC} operates as a secondary external interrupt controller. The
`xtvec.MODE[1:0]` field selects the interrupt handling mode in accordance with the RISC-V Privileged
ISA. The supported modes are as follows:

**Table 1. Interrupt Handling Mode Encoding**

| xtvec.MODE[1:0] | Interrupt Handling Mode |
|-----------------|-------------------------|
| 2'b00           | Legacy Direct, specified by RISC-V Privileged ISA |
| 2'b01           | Legacy Vectored, specified by RISC-V Privileged ISA |
| 2'b1x           | Nested modes, requires Smenvi/Ssenvi extension |

If the Smenvi/Ssenvi extension is not implemented, the MODE[1] bit is read-only zero. All external
interrupts are delivered to the hart via the major external interrupt source. Interrupt nesting is not
supported.
### 4.2. External Interrupt Configuration Registers

{uCLIC} inherits a valuable subset of the external interrupt configuration interface defined by RISC-V
AIA for the Advanced Platform Level Interrupt Controller (APLIC).

**Table 2. External Interrupt Domain and Source Configuration Registers**

| Offset | Register name | Access | Description |
|--------|---------------|--------|-------------|
| 0x0000 | domaincfg     | RW     | M/S-mode domain configuration register |
| 0x0004 | sourcecfg1    | RW     | M/S-mode interrupt #1 source configuration register |
| ...    | ...           | ...    | ... |
| 0x0FFC | sourcecfg1023 | RW     | M/S-mode interrupt #1023 source configuration register |
…
0x0FFC sourcecfg1023 RW M/S-mode interrupt #1023 source configuration
register
#### 4.2.1. Interrupt Domain Configuration (domaincfg)

The domain configuration register allows enabling/disabling interrupts and configuring interrupt
delivery mode at the domain level.

**Table 3. Interrupt Domain Configuration (domaincfg) Register Layout**

| Field | Position | Access | Description |
|-------|----------|--------|-------------|
| IE    | 31       | RW     | Domain-wide interrupt-enable |
| DM    | 0        | RO     | Domain mode, fixed to direct delivery (read-only zero) |

> **NOTE:** An implementation may extend the number of interrupt delivery modes to allow
connection of targets other than {uCLIC}-enabled cores.
#### 4.2.2. Interrupt Source Configuration (sourcecfgK)

Each implemented {uCLIC} interrupt has a dedicated source configuration register that integrates
all parameters associated with this interrupt. The layout of the interrupt source configuration
register depends on the value of the delegation flag D, which is accessible in Machine domain
configuration and is always read-only zero in Supervisor domain configuration (assuming the S
mode domain has no child).

**Table 4. Non-delegated Interrupt Source Configuration (sourcecfgK) Register Layout**

| Field       | Position | Access | Description |
|-------------|----------|--------|-------------|
| IE          | —        | RO     | Read-only interrupt-enable |
| IP          | —        | RO     | Read-only interrupt-pending |
| IPRIO[7:0]  | 23:16    | RW     | Interrupt priority |
| D           | 10       | RW     | Machine-domain interrupt source delegation, read-only zero in S-domain |
| SM[2:0]     | 2:0      | RW     | Source mode |

*sourcecfgK.D = 0*

To reduce register address reservation, the PRIO field is moved from the APLIC targetK[1..1023]
registers. The number of significant bits in `sourcecfgK.IPRIO` is equal to `PRIO_LEN`, where `PRIO_LEN` is
an implementation-specific option that can be any integer in the range 1..8. A zero priority value
(`sourcecfgK.IPRIO = 0`) is reserved and effectively disables the interrupt source. Lower numeric
values (greater than zero) correspond to a higher priority. The value `sourcecfgK.IPRIO = 1` is the
lowest numeric value that shall always be supported by the implementation (can be the only one in
the case of `PRIO_LEN = 1`).

It is allowed to assign the same priority to multiple interrupt sources. The effective interrupt
priority is the composite value `{IPRIO, IID}`, where an interrupt source with a lower ID has higher
priority than other sources with the same configurable priority value.

The IE and IP fields are specific to {uCLIC} (reserved in the case of APLIC) and provide a read-only
view of the interrupt-pending and interrupt-enable bits, replacing the `eieK[0..31]` and `eipK[0..31]`
arrays used by APLIC.

If delegation is enabled for the interrupt source K (`sourcecfgK.D = 1`, accessible only via M-domain
interface), then the remaining fields of sourcecfgK are read-only zeros in M-domain and have an
extended layout in S-domain.

**Table 5. Delegated Interrupt Source Configuration Register (sourcecfgK) Layout**

| Field | Position | Access | Description |
|-------|----------|--------|-------------|
| D     | 10       | RW     | Machine domain interrupt source delegation is enabled |
| CHILD | 9:0      | RO     | Child index (read-only zero, single child only) |

*sourcecfgK.D = 1*

> **NOTE:** As `sourcecfgK.D` is invisible in the Supervisor domain, the effective value of the non-delegated source configuration is read-only zero.
### 4.3. External Interrupt-Enable and Interrupt-Pending Control Registers

{uCLIC} implements a subset of the interrupt-pending and interrupt-enable control interface
defined by RISC-V AIA for APLIC. In addition to set-by-number and clear-by-number operations,
there are read-only interrupt-pending and interrupt-enable bits mirrored in the `sourcecfgK` source
configuration register.

**Table 6. External Interrupt-Enable and Interrupt-Pending Control Registers**

| Offset | Register name | Access | Description |
|--------|---------------|--------|-------------|
| 0x4000 | setipnum      | RW     | M/S-mode set interrupt-pending by number |
| 0x4004 | clripnum      | RW     | M/S-mode clear interrupt-pending by number |
| 0x4008 | setienum      | RW     | M/S-mode set interrupt-enable by number |
| 0x400C | clrienum      | RW     | M/S-mode clear interrupt-enable by number |

M-mode and S-mode access to the interrupt-enable or interrupt-pending bit with IID = K depends
on the setting of the corresponding Machine domain delegation bit in the `sourcecfgK.D` register. If
Machine domain `sourcecfgK.D = 1` (delegation to the child domain enabled), then M-mode writes to
the listed registers are ignored whereas S-mode writes are accepted. If Machine domain
`sourcecfgK.D = 0` (delegation to the child domain disabled), then M-mode writes are accepted and S
mode writes are ignored.

> **NOTE:** The entire {uCLIC} interface is optimized for access by interrupt identity number
(IID) to avoid unnecessary calculation of the bit positions. Hardware
implementation is also simplified as there is no need to construct APLIC-like
`eipK/eieK` 32-bit values based on per-interrupt delegation configuration.
### 4.4. External Interrupt Delivery Control Registers

Like the AIA APLIC in direct delivery mode, {uCLIC} provides the interrupt delivery control (IDC)
register structure to control the interrupt handling.

**Table 7. External Interrupt Delivery Control Registers**

| Offset | Register name | Access | Description |
|--------|---------------|--------|-------------|
| 0x0000 | idelivery     | RW     | M/S-mode external interrupt delivery enable |
| 0x0008 | ithreshold    | RW     | M/S-mode external interrupt threshold |
| 0x0010 | compli        | RO     | M/S-mode top claimed external interrupt complete |
| 0x0014 | iforce        | RW     | M/S-mode force external interrupt |
| 0x0018 | topi          | RO     | M/S-mode top priority external interrupt information |
| 0x001C | claimi        | RW     | M/S-mode top priority external interrupt claim |
#### 4.4.1. External Interrupt Delivery (idelivery)

The `idelivery` register controls {uCLIC} interrupt delivery enable and preemption level
configuration.

**Table 8. External Interrupt Delivery Configuration (idelivery) Register Layout**

| Field       | Position | Access | Description |
|-------------|----------|--------|-------------|
| LLEN[2:0]   | 18:16    | RW     | Number of most significant bits in the composite interrupt priority designated for the preemption level. Requires Smenvi/Ssenvi, otherwise read-only zero. |
| ENABLE      | 0        | RW     | 0 - disable external interrupt delivery, 1 - enable delivery |

If the Smenvi/Ssenvi extension is not implemented, then `idelivery.LLEN` is read-only zero.
9
#### 4.4.2. External Interrupt Force (iforce)

The `iforce` register is the external interrupt force interface. Writing a non-zero value to this register
forces {uCLIC} to report the interrupt with the corresponding identity number ignoring the actual
state of the corresponding delegation, enable, and pending bits. This functionality is intended for
debug purposes.

**Table 9. External Interrupt Force (iforce) Register Layout**

| Field     | Position | Access | Description |
|-----------|----------|--------|-------------|
| IID[9:0]  | 9:0      | RW     | External interrupt identity number |

The `iforce.IID` field bit width is implementation-specific and depends on the number of
implemented external interrupt sources. The number of writable bits must be equal to `log2(IID_MAX
+ 1)`, where `IID_MAX` is the number of implemented external interrupt sources.
#### 4.4.3. External Interrupt Threshold (ithreshold)

The `ithreshold` register allows configuring the minimal priority of the pending-and-enabled
interrupt required to assert an interrupt trap request towards the core.

**Table 10. Interrupt Threshold (ithreshold) Register Layout**

| Field       | Position | Access | Description |
|-------------|----------|--------|-------------|
| ITRSH[7:0]  | 7:0      | RW     | Current priority threshold. Always implemented. |

`ITRSH` is always implemented as a `PRIO_LEN`-bit-wide field that allows disabling all external
interrupts of priority lower than the threshold according to the following rules:

- A zero value in `ithreshold.ITRSH` effectively enables all priorities.
- A non-zero value masks external interrupts of priorities less than or equal to the threshold
(numeric value greater than or equal, `sourcecfgK.IPRIO >= ithreshold.ITRSH`). Masked interrupts
cannot assert the trap request towards the hart.

> **NOTE:** If `PRIO_LEN = 1` (all interrupts have the same priority), then the `ithreshold` register
can be implemented as read-only zero.
#### 4.4.4. External Interrupt Claim (claimi)

The `claimi` register is the external interrupt claim interface. A read returns the top priority
pending-and-enabled external interrupt whose composite priority (IPRIO) is numerically less than
or equal to the current hardware preemption-level threshold. A zero value indicates that no such
interrupt exists and the read has no side effects. A non-zero read claims the corresponding
interrupt.

**Table 11. External Interrupt Claim (claimi) Register Layout**

| Field       | Position | Access | Description |
|-------------|----------|--------|-------------|
| IPRIO[7:0]  | 23:16    | RO     | External interrupt priority |
| IID[9:0]    | 9:0      | RO     | External interrupt identity number |

The interrupt identity (`claimi.IID`) field bit width is implementation-specific and depends on the
number of implemented external interrupt sources. The number of bits is equal to `log2(IID_MAX
+ 1)`, where `IID_MAX` is the number of implemented external interrupt sources.
The interrupt priority (`claimi.IPRIO`) field bit width is implementation-specific and depends on the
`PRIO_LEN` design-time option.
#### 4.4.5. External Interrupt Complete (compli)

The `compli` register is the external interrupt complete interface. If Smenvi/Ssenvi is not implemented
or legacy interrupt handling is selected (`xtvec.MODE = 2'b0x`), then `compli` is read-only zero with no side
effects.

**Table 12. External Interrupt Complete (compli) Register Layout**

| Field       | Position | Access | Description |
|-------------|----------|--------|-------------|
| IPRIO[7:0]  | 7:0      | RO     | Hardware preemption-level threshold after completion. A zero value means no threshold; all preemption levels are enabled. |
#### 4.4.6. Top Priority Pending Interrupt (topi)

The `topi` read-only register allows reading the top priority pending and enabled interrupt
information. Unlike the `claimi` register, reading the `topi` register has no side effects (i.e., it does not
claim the interrupt).

**Table 13. Top Priority Pending Interrupt (topi) Register Layout**

| Field       | Position | Access | Description |
|-------------|----------|--------|-------------|
| IPRIO[7:0]  | 23:16    | RO     | External interrupt priority |
| IID[9:0]    | 9:0      | RO     | External interrupt identity number |

The bit width of the interrupt identity (`topi.IID`) and priority (`topi.IPRIO`) fields is implementation
specific and must be equal to the corresponding fields in the `claimi` register.
11
## 5. External Nested Vectored Interrupt Extension (Smenvi/Ssenvi)

The {uCLIC} external nested vectored interrupt extension (Smenvi/Ssenvi) is an optional feature that
enables nested interrupt handling modes and supports a hardware interrupt vector table.

This extension specifies the features as follows:

- The {uCLIC} nested interrupt handling modes (`xtvec.MODE = 2'b1x`).
- The {uCLIC} hardware support for interrupt preemption levels (hardware threshold).
- Optional hardware interrupt vector table.
### 5.1. Interrupt Handling Mode (xtvec.MODE)

If Smenvi/Ssenvi extension is implemented, then `xtvec.MODE` field is extended to support Nested
interrupt handling modes in addition to the Legacy modes as follows:

**Table 14. Interrupt Handling Mode Encoding**

| xtvec.MODE[1:0] | Interrupt Handling Mode |
|-----------------|-------------------------|
| 2'b0x           | Legacy Modes, specified by RISC-V Privileged ISA |
| 2'b10           | Nested Direct, specified by Smenvi/Ssenvi extension |
| 2'b11           | Nested Vectored, specified by Smenvi/Ssenvi extension |

If Supervisor mode is implemented: `stvec.MODE[1]` is a read-only alias of `mtvec.MODE[1]`.
`stvec.MODE[0]` remains writable.
In Nested modes (xtvec.MODE=2b1x), all major interrupt sources (except M-mode and S-mode major
external interrupts) are redirected through {uCLIC} inputs:
• The corresponding pending bits in xip/xiph and enable bits in xie/xieh CSRs are read-only zeros.
• The corresponding delegation bits in mideleg/midelegh CSRs are read-only zeros.
• Redirected major interrupts have the external interrupt identity numbers equal to its major IDs.
• {uCLIC} enable, pending, and delegation bits control the major interrupt sources through the
MMIO register interface.
### 5.2. Interrupt Preemption Levels

If the Smenvi/Ssenvi extension is enabled, then {uCLIC} shall implement the `idelivery.LLEN` field to
hold the number of most significant bits in the configurable interrupt priority (`sourcecfgK.IPRIO`)
that are treated as the interrupt preemption level. The remaining less significant bits of the
`sourcecfgK.IPRIO` are treated as the interrupt priority within the same preemption level.

The {uCLIC} interrupt controller implements and manages a hardware preemption-level threshold
that holds the preemption level of all claimed but not completed interrupts.
> **NOTE:** An implementation may use a bit array of size `2^idelivery.LLEN` to hold claimed
interrupt preemption levels. In such a case, the interrupt claim/complete shall
set/clear the bit corresponding to the preemption level of the claimed/completed
interrupt. The number of interrupt preemption levels < 32 is sufficient for most
scenarios, which allows using a smaller bit array and reduces hardware resource
consumption.

The resulting interrupt request signal is asserted by {uCLIC} only when a pending-and-enabled
interrupt has a preemption level higher (numeric value is lower) than the hardware preemption
level threshold. This allows interrupts of higher preemption level to preempt lower-level interrupt
handlers that should execute with global interrupts enabled (`xstatus.IE = 1`).

> **NOTE:** Unlike the hardware preemption-level threshold, the software threshold `ithreshold`
register includes all priority bits (preemption level and priority portion).
### 5.3. Interrupt Cause Register (xcause)

The Smenvi/Ssenvi extension modifies the value reported in the `xcause` register on an interrupt
trap:

- In **Nested Direct mode** (`xtvec.MODE = 2'b10`), `xcause` reports the major external interrupt ID,
consistent with the RISC-V Privileged ISA.
- In **Nested Vectored mode** (`xtvec.MODE = 2'b11`), `xcause` reports the {uCLIC} external interrupt ID. The
hart uses this value to compute the vector table offset.
### 5.4. Interrupt Claim and Complete

If Nested mode is selected (`xtvec.MODE = 2'b1x`), then a non-zero read of the `claimi` register has the
following additional side effects:

- The pending bit of the claimed interrupt is cleared.
- If the interrupt has strictly higher priority than the current hardware threshold (`IPRIO < HW_TH`),
the hardware threshold is raised to the priority of the claimed interrupt.
- If the interrupt priority equals the current hardware threshold (`IPRIO == HW_TH`), the hardware
threshold remains unchanged.
- If the highest priority pending-and-enabled interrupt has a priority less than the current
hardware threshold (`IPRIO > HW_TH`), the read has no side effects and returns a zero value.

> **NOTE:** Only interrupts with strictly higher priority than the hardware threshold (`IPRIO <
HW_TH`) can force a trap request towards the hart. Interrupts at the same priority as
the hardware threshold (`IPRIO == HW_TH`) are claimable via a `claimi` read but cannot
force a trap request.

The `compli` register is the external interrupt complete interface. A read to this register completes the
top priority claimed interrupt. The {uCLIC} interrupt controller automatically sets the hardware
priority threshold to the state before the interrupt. The read returns the updated hardware
threshold value in the `sourcecfgK.IPRIO` format: the `LLEN` most-significant bits contain the
preemption level; the remaining lower bits are read as zero. A write to `compli` has no effect.
#### 5.4.1. Nested Direct Interrupt Handling Mode

When Nested Direct interrupt handling mode is selected (`xtvec.MODE[1:0] = 2'b10`), then `xtvec[31:2]` is
treated as the address of the shared trap handler.

The Nested Direct interrupt handling sequence is as follows:

- **REQUEST:** The {uCLIC} interrupt controller asserts the major external interrupt request signal
whenever a pending-and-enabled external interrupt source has a preemption level higher
(numeric value is lower) than the hardware preemption-level threshold, and priority higher
(numeric value is lower) than the current software threshold (`ithreshold.ITRSH`).
- **TRAP:** When the hart detects the major external interrupt request (and the global interrupt flag
in `xstatus` CSR is set), it fills the `xepc`, `xstatus`, and `xcause.I` fields and loads the major external
interrupt identity number into `xcause.IID` and enters the shared trap handler.
- **CLAIM:** In order to get the top-priority interrupt identity number, the shared software interrupt
handler must claim the interrupt by an explicit read of the `claimi` register.
The {uCLIC} interrupt controller sets the hardware threshold to the preemption level of the
claimed interrupt (sets the corresponding bit in the hardware threshold array).
- **HANDLE:** The shared trap handler calls the corresponding interrupt handler according to the
external interrupt identity number obtained from reading the `claimi` register.
- **COMPLETE:** When the interrupt handler completes, the shared trap handler triggers the
interrupt completion (reads the `compli` register). The {uCLIC} interrupt controller updates the
hardware threshold by clearing the bit corresponding to the preemption level of the completed
interrupt.

The following pseudocode illustrates the Nested Direct interrupt handling flow:

```c
// Single entry for all interrupts and exceptions.
// Interrupts of higher preemption level can preempt.
// Interrupts of same and lower preemption level share single context frame
// saved on stack at the moment of first trap.
interrupt_dispatcher:
  save_context()
  cause = csr_read(cause)
  if (cause > 0)
    goto exception_trap
  IID = mmio_read(IDC.CLAIMI)   // claim the interrupt
  enable_irq()                  // enable interrupts to allow preemption
dispatch_loop:
  irq_vector[IID]()
  IID = mmio_read(IDC.CLAIMI)   // claim P&E interrupt of same level if any
  if (IID != 0)
    goto dispatch_loop
dispatch_exit:
  disable_irq()                 // disable interrupts to prevent preemption
  mmio_read(IDC.COMPLI)         // complete
  restore_context()
  mret
```
### 5.5. Interrupt Vector Table

The supported hardware interrupt vector table is an optional feature that is implemented in the
core and can be enabled by setting `xtvec.MODE` to Nested Vectored (`2'b11`). This requires the core to
automatically claim the interrupt asserted by {uCLIC} in order to get the index (external interrupt
identity number) and load the PC with the value from the vector entry corresponding to the
identity number of the claimed interrupt.

> **NOTE:** Unlike the Direct interrupt handling mode (`xtvec.MODE = 2'b00`), the Nested Vectored
mode (`xtvec.MODE = 2'b11`) requires each vector table entry to hold the address of the
corresponding interrupt handler.

**Table 15. External Interrupt Vector Table Structure**

| Index | Vector          | Description |
|-------|-----------------|-------------|
| 0     | exception_vec   | Address of shared exception handler |
| 1     | ext_int_vec1    | Address of handler for external interrupt with ID=1 |
| 2     | ext_int_vec2    | Address of handler for external interrupt with ID=2 |
| ...   | ...             | ... |
| 1023  | ext_int_vec1023 | Address of handler for external interrupt with ID=1023 |

If {uCLIC} operates in Nested mode, then IVT entries that correspond to
implemented major interrupt IDs refer to the major interrupt handlers.
#### 5.5.1. Nested Vectored Interrupt Handling Mode

When Nested Vectored interrupt handling mode is selected (`xtvec.MODE[1:0] = 2'b11`), then `xtvec[31:2]`
is treated as the address of the interrupt vector table.

The Nested Vectored interrupt handling sequence is as follows:

- **REQUEST:** The {uCLIC} interrupt controller asserts the major external interrupt request signal
whenever a pending-and-enabled external interrupt source has a preemption level higher
(numeric value is lower) than the hardware preemption-level threshold, and priority higher
(numeric value is lower) than the current software threshold (`ithreshold.ITRSH`).
- **TRAP:** When the hart detects the major external interrupt request, it fills the `xepc` and `xstatus`
registers, sets the `xcause.I` flag, and loads the major external interrupt identity number into the
`xcause.IID` field.
- **CLAIM:** The hart claims the top priority pending and enabled interrupt by an implicit read of
the `claimi` register. The {uCLIC} interrupt controller sets the hardware threshold to the
preemption level of the claimed interrupt (sets the corresponding bit in the hardware threshold
array).
- **HANDLE:** The hart loads the PC from the hardware interrupt vector table entry corresponding
to the identity number of the claimed interrupt.
- **COMPLETE:** Before returning, the software interrupt handler must complete the interrupt by
an explicit read of the `compli` register. The {uCLIC} interrupt controller updates the hardware
threshold by clearing the bit corresponding to the preemption level of the completed interrupt
(clears the corresponding bit in the hardware threshold array).

The following pseudocode illustrates the Nested Vectored interrupt handling flow:

```c
// Individual handlers for high priority level interrupts.
// Context frame can be optimized for specific interrupt handler if needed.
// HW claims interrupt and jumps to corresponding vector entry according to
// the interrupt ID.
irq_handler_N:
  save_context_N()        // interrupt N specific context save
  enable_irq()            // allow preemption by higher priority interrupts
  //
  // interrupt N handling code
  //
  disable_irq()           // prevent preemption by lower priority interrupts
  mmio_read(IDC.COMPLI)   // complete the interrupt
  restore_context_N()     // interrupt N specific context restore
  mret
```

The following pseudocode illustrates the shared flow for low-priority interrupts that are dispatched
by a common handler:

```c
// Shared entry/exit point for low priority level interrupts (optional).
// Context frame is common for all low-level interrupts, and can be reused
// for all of them without saving/restoring context in the dispatch loop.
// HW still claims the interrupt and jumps to vector entry according
// to the interrupt ID, but the vector entry points to the common irq_dispatcher.
irq_dispatcher:
  save_context()
  IID = csr_read (mcause)     // get IID claimed by HW
  enable_irq()
dispatch_loop:
  //
  software_vector[IID]()      // Call interrupt handler by IID
  //
  IID = mmio_read(IDC.CLAIMI) // claim P&E interrupt of same level if any
  if (IID != 0)
    goto dispatch_loop
dispatch_exit:
  disable_irq()
  mmio_read(IDC.COMPLI)       // complete interrupt
  restore_context()
  mret
```
The following pseudocode illustrates the shared flow for low-priority interrupts that are dispatched
by a common handler:
// Shared entry/exit point for low priority level interrupts (optional).
// Context frame is common for all low-level interrupts, and can be reused
// for all of them without saving/restoring context in the dispatch loop.
// HW still claims the interrupt and jumps to vector entry according
// to the interrupt ID, but the vector entry points to the common irq_dispatcher.
irq_dispatcher:
  save_context()
  IID = csr_read (mcause)     // get IID claimed by HW
  enable_irq()
dispatch_loop:
  //
  software_vector[IID]()      // Call interrupt handler by IID
16
  //
  IID = mmio_read(IDC.CLAIMI) // claim P&E interrupt of same level if any
  if (IID != 0)
    goto dispatch_loop
dispatch_exit:
  disable_irq()
  mmio_read(IDC.COMPLI)       // complete interrupt
  restore_context()
  mret
17
## 6. Summary of Changes

All features added by {uCLIC} extensions fit into MMIO registers and have no
dependencies on extensions other than RISC-V Privileged ISA. The Smenvi/Ssenvi
extension does not affect the list of configuration registers.

**Table 16. New Control Registers Added by Smuclic/Ssuclic**

| Added Registers        | Num  | Comment |
|------------------------|------|---------|
| M-mode MMIO registers  | 1034 | Number reflects amount of reserved MMIO addresses |
| S-mode MMIO registers  | 1034 | Number reflects amount of reserved MMIO addresses |

> **NOTE:** The number of implemented MMIO registers depends on the configured number of
external interrupts and can be calculated as: `1 + N + 10`, where N is the number of
supported external interrupts which may vary in the range 1..1023.
18