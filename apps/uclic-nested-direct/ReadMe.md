# Unified Interrupt Architecture (UIA) Demo, Nested Direct Mode

UIA uCLIC Nested Direct Mode with Software Driven Late Preemption and Tail Chaining.

## Folder content

```
 linker.ld           - linker script
 main.c              - test application source file
 Makefile            - build script
 ReadMe.md           - this file
```
## RISC-V Extensions and Dependencies

### RISC-V HART

- Major interrupts (except major external interrupt) are redirected via external IC (if uCLIC _Nested Direct_ mode is enabled)

### External Interrupt Controller

- uCLIC == RISC-V AIA APLIC
- Level threshold management is implemented at Interrupt Controller side

## Demo scenario

```
  1. configure uCLIC
  2. configure 3 interrupts

    eiid    level   iprio   trig    comment
    ----------------------------------------
     10       1       1     edge+   highest
     11       15      1     edge+   medium
     16       15      2     edge+   lowest

  3. enable uCLIC delivery
  4. trigger interrupt 11 (send MSI)
  5. enable M-mode interrupts

     Prologue           Handler             Epilogue           Comment
     -----------------------------------------------------------------------------------------
  6. save frame A       irq_handler_11      preempted          sends MSI from handler, preempted by higher prio
  7. save frame B       irq_handler_10      restore frame B    preempts lower prio, starts new stack frame, sends MSI from handler
  8. continue           irq_handler_11      skip               continue after higher prio handler returns
  9. skip               irq_handler_16      restore frame A    lowest prio last, returns to main()

```

## Dependencies

Requires experimental version of RISC-V Virtual Platform (UIA uCLIC).
