# RISC-V Unified Interrupt Architecture Demo

Prove of concept for RISC-V UIA software driven late preemption and tail chaining.

## Introduction

This simple application demonstrates the flexibility and efficiency of Unified Interrupt Architecture based on RISC-V AIA standard. The goal is to improve the standard components by enabling advanced interrupt optimization technics such as "late preemption" and "tail chaining".

## Prerequisites

- Standard RV32 core (no modifications), interrupt management is set to _direct_ mode.
- AIA APLIC is used as an external interrupt controller and extended by adding preemption level management block.
- APLIC IDC (interrupt delivery control) interface is used to control interrupts, no IMISC is required at the core side.

## Build and Execute

- Build and run:

```bash
cd apps/uclic-nested-direct
make clean run
```

- Interactive debug session:

```bash
cd apps/uclic-nested-direct
make clean dbg
```
