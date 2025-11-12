/**
** @file    main.c
** @brief   RISC-V UIA Extension Demo - UIA uCLIC Software Late Preemption and Tail Chaining
**          mtvec.MODE     = 0, CLINT DIRECT interrupt handling mode
**          idelivery.MODE = 1, uCLIC PRIMARY delivery mode (major interrupts are redirected via uCLIC)
**
** @author  Alexey Khomich <reosdev@gmail.com>
**
**          Copyright (c) 2025-2026 Synopsys Inc.
**          SPDX-License-Identifier: Apache-2.0
**/

#include "arch/arch.h"
#include "uclic.h"
#include "semihost.h"
#include "printf.h"

/*
** Exception Trap Handlers
*/

static void exc_handler_ecall(void *S) {

    register unsigned int *tsf = (unsigned int *)S;     // pointer to trap stack frame
    TRACE("M-mode ECALL exception @0x%x (fid=0x%x; arg=0x%x)\n", tsf[17], tsf[4], tsf[5]);
    tsf[17] += 4;                                       // return address increment
}

/*
** Interrupt Trap Handlers
*/

static void irq_handler_10(void ) {
    TRACE("M-mode external interrupt handler #10\n");
    // TRACE("HW threshold: 0x%x\n", __meid_base[UCLIC_LTHRESHOLD]);
}

static void irq_handler_11(void ) {
    TRACE("M-mode external interrupt handler #11\n");
    msi_send(0, 10);
    TRACE("M-mode external interrupt handler #11 (continue)\n");
    // TRACE("HW threshold: 0x%x\n", __meid_base[UCLIC_LTHRESHOLD]);
}

static void irq_handler_16(void ) {
    TRACE("M-mode external interrupt handler #16\n");
    // TRACE("HW threshold: 0x%x\n", __meid_base[UCLIC_LTHRESHOLD]);
}

/*
** Application Main Function
*/

int main(void) {

    printf("\n<< UIA uCLIC Demo: Software Driven Late Preemption and Tail Chaining >>\n");

    m_irq_disable();                                // Disable M-mode interrupts

    uclic_config(UCLIC_MODE_PRIDIR, 4);             // interrupt handling mode = DIRECT
                                                    // uCLIC operation mode    = PRIMARY
                                                    // priority level width    = 4 bits

    // Configure exception traps (ecall)                                                        
    uclic_exc_config(11, 0, exc_handler_ecall);     

    // Configure interrupts (10, 11, 16)
    uclic_irq_config(10, UCLIC_ENABLED | UCLIC_PRIO(1,1) | UCLIC_TRIG_EDGE_POS, irq_handler_10 );
    uclic_irq_config(11, UCLIC_ENABLED | UCLIC_PRIO(2,1) | UCLIC_TRIG_EDGE_POS, irq_handler_11 );
    uclic_irq_config(16, UCLIC_ENABLED | UCLIC_PRIO(3,1) | UCLIC_TRIG_EDGE_POS, irq_handler_16 );

    uclic_enable(1);                                // Enable uCLIC interrupt delivery
    
    // Run scenario

    msi_send(0, 16);                                // Send MSI (irq#16) lowest prio
    msi_send(0, 11);                                // Send MSI (irq#11)
    msi_send(0, 10);                                // Send MSI (irq#10) highest prio
    
    m_irq_enable();                                 // Enable M-mode interrupts

    ecall(0, 0);                                    // Dummy ecall

    exit(0);                                        // Exit simulation
}
