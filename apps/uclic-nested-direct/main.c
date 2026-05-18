/**
** @file    main.c
** @brief   RISC-V UIA Extension Demo - UIA uCLIC Nested Direct Mode with Software Driven Late Preemption and Tail Chaining
**          mtvec.MODE = 2, Nested Direct interrupt handling mode (major interrupts are redirected via uCLIC)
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

extern void * interrupt_dispatcher;


/*
** Interrupt Trap Handlers
*/

static void irq_handler_10(void ) {
    TRACE("M-mode external interrupt handler #10\n");
    msi_send(16);
}

static void irq_handler_11(void ) {
    TRACE("M-mode external interrupt handler #11\n");
    msi_send(10);
    TRACE("M-mode external interrupt handler #11 (continue)\n");
}

static void irq_handler_16(void ) {
    TRACE("M-mode external interrupt handler #16\n");
}


/* Software Interrupt Vector Table - used by interrupt_dispatcher wrapper for all interrupts */
void (*uclic_sw_irq_vector[64])(void) = {
    [0 ... 63] = irq_default_handler,
    [10]       = irq_handler_10,
    [11]       = irq_handler_11,
    [16]       = irq_handler_16,
};

/*
** Demo Main Function
*/

int main(void) {

    printf("\n<< UIA uCLIC Demo: Nested Direct Mode with Software Driven Late Preemption and Tail Chaining >>\n");

    m_irq_disable();                                // Disable M-mode interrupts

    // interrupt handling mode = Nested Direct
    // priority level width    = 4 bits
    uclic_config(UCLIC_MODE_NEST_DIR, 4, &interrupt_dispatcher);

    // Configure interrupts (10, 11, 16)
    uclic_irq_config(10, UCLIC_ENABLED | UCLIC_PRIO(0,1)  | UCLIC_TRIG_EDGE_POS);
    uclic_irq_config(11, UCLIC_ENABLED | UCLIC_PRIO(15,1) | UCLIC_TRIG_EDGE_POS);
    uclic_irq_config(16, UCLIC_ENABLED | UCLIC_PRIO(15,5) | UCLIC_TRIG_EDGE_POS);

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
