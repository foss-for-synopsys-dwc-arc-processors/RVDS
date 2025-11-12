# Unified Interrupt Architecture (UIA) Demo

micro Core Level Interrupt Controller (uCLIC) - software driven late preemption and tail chaining.

## Folder content

```
 linker.ld           - linker script
 main.c              - test application source file
 Makefile            - build script
 ReadMe.md           - this file
```
## RISC-V Extensions and Dependencies

### RISC-V HART 

- Double Trap extension (optional)
- Major interrupts (except major external interrupt) are redirected via external IC (if uCLIC _primary_ mode is enabled)

### External Interrupt Controller

- uCLIC == RISC-V AIA APLIC 
- Level threshold management shall be implemented at IC side
- Merged sourcecfgK and targetcfgK registers (optional)

## Demo scenario

```
  1. configure uCLIC
  2. configure exceptions (only ecall)
  3. configure 3 interrupts

    eiid    level   iprio   trig    comment
    ----------------------------------------
     10       1       1     edge+   highest
     11       2       1     edge+   medium 
     16       3       1     edge+   lowest 

  4. enable uCLIC delivery
  5. trigger all configured interrupts (send MSIs) 
  6. enable M-mode interrupts

     Prologue           Handler             Epilogue           Comment
     -----------------------------------------------------------------------------------------
  7. save frame A       irq_handler_10      skip               highest prio first
  8. skip               irq_handler_11      preempted          sends MSI from handler, preempted by higher prio
  9. save frame B       irq_handler_10      restore frame B    preempts lower prio, starts new stack frame
 10. continue           irq_handler_11      skip               continue after higher prio handler returns
 11. skip               irq_handler_16      restore frame A    lowest prio last, returns to main()

     Prologue           Handler             Epilogue           Comment
     -----------------------------------------------------------------------------------------
 12. save frame C       exc_handler_ecall   restore frame C    always preempts, uses exception stack frame
```

## Dependencies

Requires experimental version of RISC-V Virtual Platform (UIA uCLIC). No RISC-V hart modifications required.
