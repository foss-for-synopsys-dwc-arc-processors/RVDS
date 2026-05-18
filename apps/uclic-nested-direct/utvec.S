.set        M_MODE_IDC_BASE_ADDR,     0x40004000
.set        IDC_CLAIMI_OFFSET,        0x1C
.set        IDC_COMPLI_OFFSET,        0x10


.globl interrupt_dispatcher


# Software interrupts dispatcher for nested direct mode, with late preemption, tail chain
interrupt_dispatcher:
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
    ## CONTEXT STORE END

    bgtz    t0, uclic_exception_trap        # jump to exception handling

    la      t0, M_MODE_IDC_BASE_ADDR        # uCLIC M-mode mmio base address
    lw      t2, IDC_CLAIMI_OFFSET(t0)       # read claimi -> claim interrupt, move HW threshold to claimed level

    csrsi   mstatus, 0x08                   # ENABLE M-MODE INTERRUPTS (mstatus.MIE)
    ## CRITICAL TRAP PROLOGUE END


dispatch_loop:
    la      t1, uclic_sw_irq_vector         # interrupt vector table base address
    srli    t2, t2, 14
    add     t1, t1, t2
    lw      t1, 0(t1)                       # load interrupt vector (pointer to handler)
    jalr    ra, t1                          # call uclic_sw_irq_vector[iid]

    la      t0, M_MODE_IDC_BASE_ADDR
    lw      t2, IDC_CLAIMI_OFFSET(t0)       # claim next on the same level (if any)

    bgtz    t2, dispatch_loop               # claimi is not zero -> handle claimed interrupt, otherwise recover trap context


dispatch_exit:
    ## CRITICAL TRAP EPILOGUE BEGIN
    lw      t1, 16 * 4(sp)
    csrw    mstatus, t1                     # DISABLE M-MODE INTERRUPTS (mstatus.MIE)

    lw      zero, IDC_COMPLI_OFFSET(t0)     # Complete

uclic_trap_epilogue:
    ## CONTEXT RE-STORE BEGIN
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

    lw      t0, 17 * 4(sp)
    csrw    mepc, t0

    lw      t0,  1 * 4(sp)
    addi    sp, sp, (4 * 32)

    mret
    ## CRITICAL TRAP EPILOGUE END


uclic_exception_trap:
    la      t1, exc_default_handler
    jalr    ra, t1                            # call exception handler
    j       uclic_trap_epilogue
