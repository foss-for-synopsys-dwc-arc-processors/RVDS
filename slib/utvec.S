### 
### @file   utvec.S
### @brief  UIA uCLIC example application 
###         M-mode DIRECT mode trap wrapper (mtvec.MODE = 0) for uCLIC in PRIMARY mode (idelivery.MODE = 1)
###         EXPERIMENTAL: Software driven late preemtion and tail chaining
###
### @author Alexey Khomich <reosdev@gmail.com>
### 
###         Copyright (c) 2025-2026 Synopsys Inc.
###         SPDX-License-Identifier: Apache-2.0
###

.global     _uclic_trap_wrapper

.extern     trap_vector

.section    ".text"

.set        M_MODE_IDC_BASE_ADDR,     0x40004000
.set        IDC_CLAIMI_OFFSET,        0x14
.set        IDC_COMPLI_OFFSET,        0x10


# eXperimental M-mode trap entry point

_uclic_trap_wrapper:

    ## CRITICAL TRAP PROLOGUE BEGIN

    addi    sp, sp, -(4*32)
    
    sw      t0,  1 * 4(sp)
    csrr    t0, mstatus
    sw      t0, 16 * 4(sp)
    csrr    t0, mepc
    sw      t0, 17 * 4(sp)
    csrr    t0, mcause                      # Exception/Interrupt trap cause
    sw      t0, 18 * 4(sp)

    sw      ra,  0 * 4(sp)
    sw      t1,  2 * 4(sp)
    sw      t2,  3 * 4(sp)
    sw      a0,  4 * 4(sp)
    sw      a1,  5 * 4(sp)
    sw      a2,  6 * 4(sp)
    sw      a3,  7 * 4(sp)
    sw      a4,  8 * 4(sp)
    sw      a5,  9 * 4(sp)
    sw      a6, 10 * 4(sp)
    sw      a7, 11 * 4(sp)
    sw      t3, 12 * 4(sp)
    sw      t4, 13 * 4(sp)
    sw      t5, 14 * 4(sp)
    sw      t6, 15 * 4(sp)

    bgtz    t0, _uclic_exception_trap       # jump to exception handling

    la      t0, M_MODE_IDC_BASE_ADDR        # uCLIC M-mode mmio base address
    lw      t2, IDC_CLAIMI_OFFSET(t0)       # read claimi -> claim interrupt, move HW threshold to claimed level


_m_irq_loop:

    ## CRITICAL TRAP PROLOGUE END 

    li      t3, 0x400
    csrc    mstatush, t3                    # clear mstatush.MDT
    csrsi   mstatus, 0x08                   # ENABLE M-MODE INTERRUPTS (mstatus.MIE)    

    la      t1, uclic_trap_vector + 128     # interrupt vector table base address
    srli    t2, t2, 14                      # (claimi >> 16) * 4 = offset in vector table
    add     t1, t1, t2                      # addr of m_trap_vector[EIID]
    lw      t1, 0(t1)                       # load interrupt vector (pointer to handler)

    jalr    ra, t1                          # call m_trap_vector[eiid]

    ## CRITICAL TRAP EPILOGUE BEGIN

    li      t3, 0x400
    csrs    mstatush, t3                    # set mstatush.MDT (clears mstatus.MIE)

    la      t0, M_MODE_IDC_BASE_ADDR
    lw      t2, IDC_COMPLI_OFFSET(t0)       # read compli -> complete interrupt, move HW threshold back to pre-claimed state 
    lw      t2, IDC_CLAIMI_OFFSET(t0)       # read claimi -> claim interrupt (if any), move HW threshold to claimed level

    bgtz    t2, _m_irq_loop                 # claimi is not zero -> handle calimed interrupt, otherwise recover trap context


_uclic_trap_epilogue:

    lw      t6, 15 * 4(sp)
    lw      t5, 14 * 4(sp)
    lw      t4, 13 * 4(sp)
    lw      t3, 12 * 4(sp)
    lw      a7, 11 * 4(sp)
    lw      a6, 10 * 4(sp)
    lw      a5,  9 * 4(sp)
    lw      a4,  8 * 4(sp)
    lw      a3,  7 * 4(sp)
    lw      a2,  6 * 4(sp)
    lw      a1,  5 * 4(sp)
    lw      a0,  4 * 4(sp)
    lw      t2,  3 * 4(sp)
    lw      t1,  2 * 4(sp)
    lw      ra,  0 * 4(sp)

    lw      t0, 16 * 4(sp)
    csrw    mstatus, t0
    lw      t0, 17 * 4(sp)
    csrw    mepc, t0                            

    lw      t0,  1 * 4(sp)

    addi    sp, sp, (4 * 32) 

    mret

    ## CRITICAL TRAP EPILOGUE END





_uclic_exception_trap:

    li      t3, 0x400
    csrc    mstatush, t3                    # clear mstatush.MDT

    slli    t0, t0, 2                       # cause <<= 2 (convert index to offset)            
    la      t1, uclic_trap_vector           # load exception vector table base address
    add     t1, t1, t0
    lw      t0, 0(t1)                       # t0 = M-mode trap vector (pointer to naimed exception handler) 

    addi    a0, sp, 0                       # pass pointer to trap stack frame to the exception handlers    

    jalr    ra, t0                          # call uclic_trap_vecor[cause]

    j       _uclic_trap_epilogue
