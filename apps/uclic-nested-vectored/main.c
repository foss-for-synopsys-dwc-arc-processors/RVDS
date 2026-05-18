/**
** @file    main.c
** @brief   RISC-V UIA Extension Demo - UIA uCLIC Nested Vectored Mode with Low Priority Interrupts Chaining
**          mtvec.MODE = 3, Nested Vectored interrupt handling mode (major interrupts are redirected via uCLIC)
**
** @author  Evgenii Paltsev
**
**          Copyright (c) 2025-2026 Synopsys Inc.
**          SPDX-License-Identifier: Apache-2.0
**/

#include "arch/arch.h"
#include "uclic.h"
#include "semihost.h"
#include "printf.h"

extern void interrupt_dispatcher(void);
extern void irq_10_handler(void);

/*
** Interrupt Trap Handlers
*/

void irq_handler_10(void ) {
    TRACE("M-mode external interrupt handler #10\n");
}

void irq_handler_11(void ) {
    TRACE("M-mode external interrupt handler #11\n");
    msi_send(10);
    TRACE("M-mode external interrupt handler #11 (continue)\n");
}

void irq_handler_16(void ) {
    TRACE("M-mode external interrupt handler #16\n");
}

/* Software Interrupt Vector Table - used by interrupt_dispatcher wrapper for low priority interrupts,
 * which are handled in a chained manner */
void (*uclic_sw_irq_vector[64])(void) = {
    [0 ... 63] = irq_default_handler,
    [11]       = irq_handler_11,
    [16]       = irq_handler_16,
};

/* Hardware Trap Vector Table - used traps vectoring performed by hardware. High priority interrupts
 * with individual handlers are installed directly. */
void (*uclic_hw_trap_vector[64])(void) __attribute__((aligned(4))) = {
    [0 ... 63] = interrupt_dispatcher,
    [0]        = 0,                    // entry 0 - exception vector (not used in this demo)
    [10]       = irq_10_handler,
};

/*
** Demo Main Function
*/

int main(void) {

    printf("\n<< UIA uCLIC Demo: Nested Vectored Mode with Low Priority Interrupts Chaining >>\n");

    m_irq_disable();                                // Disable M-mode interrupts

    // interrupt handling mode = Nested Vectored
    // priority level width    = 4 bits
    uclic_config(UCLIC_MODE_NEST_VEC, 4, uclic_hw_trap_vector);

    // Configure interrupts (10, 11, 16)
    uclic_irq_config(10, UCLIC_ENABLED | UCLIC_PRIO(0,1) | UCLIC_TRIG_EDGE_POS);
    uclic_irq_config(11, UCLIC_ENABLED | UCLIC_PRIO(15,1) | UCLIC_TRIG_EDGE_POS);
    uclic_irq_config(16, UCLIC_ENABLED | UCLIC_PRIO(15,2) | UCLIC_TRIG_EDGE_POS);

    uclic_enable(1);                                // Enable uCLIC interrupt delivery


    // Run scenario
    // IRQ 11 is triggered by US
    // -> IRQ 11 handler will trigger IRQ 10, which will preempt IRQ 11 handler
    //    -> IRQ 10 handler will trigger IRQ 16 and then return
    //    IRQ 11 handler will resume and return
    // -> IRQ 16 handler will run after IRQ 11 handler returns (tail chaining)

    msi_send(11);                                   // Send MSI (irq#11)
    m_irq_enable();                                 // Enable M-mode interrupts

    exit(0);                                        // Exit simulation
}
