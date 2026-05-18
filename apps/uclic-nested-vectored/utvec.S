.set        M_MODE_IDC_BASE_ADDR,     0x40004000
.set        IDC_CLAIMI_OFFSET,        0x1C
.set        IDC_COMPLI_OFFSET,        0x10
.set        MSI_BASE_ADDR,            0x40001CDC


.globl irq_10_handler
.globl interrupt_dispatcher



# High priority interrupt handler for nested vectored mode, individual entry, vectored by hardware
irq_10_handler:
    addi    sp, sp, -(4*32)
    sw      t0,  1 * 4(sp)
    csrr    t0, mepc
    sw      t0, 17 * 4(sp)

    csrrsi  t0, mstatus, 0x08               # ENABLE M-MODE INTERRUPTS
    sw      t0, 16 * 4(sp)
    # HANDLER CODE BEGIN


    # Irq 10 handler: just trigger another interrupt (irq 16)
    sw      t1,  2 * 4(sp)
    la      t0,  MSI_BASE_ADDR
    li      t1,  16
    sw      t1,  0(t0)                       # write to MSI to trigger interrupt
    lw      t1,  2 * 4(sp)


    # HANDLER CODE END
    lw      t0, 16 * 4(sp)
    csrw    mstatus, t0                     # DISABLE M-MODE INTERRUPTS

    la      t0, M_MODE_IDC_BASE_ADDR
    lw      zero, IDC_COMPLI_OFFSET(t0)     # complete interrupt

    lw      t0, 17 * 4(sp)
    csrw    mepc, t0
    lw      t0,  1 * 4(sp)
    addi    sp, sp, (4*32)

    mret




# Software dispatcher for low priority interrupts in nested vectored mode
# Software dispatcher is optional and all interrupts can have individual hardware trap vector entries
interrupt_dispatcher:
    addi    sp, sp, -(4*32)
    sw      t0,  1 * 4(sp)
    csrr    t0, mepc
    sw      t0, 17 * 4(sp)

    sw      t2,  3 * 4(sp)
    csrr    t2, mcause                      # get interrupt claimed by HW

    csrrsi  t0, mstatus, 0x08               # ENABLE M-MODE INTERRUPTS
    sw      t0, 16 * 4(sp)

    sw      ra,  0 * 4(sp)                  # save ra, t1, t3-t6, a0-a7 to stack
    sw      t1,  2 * 4(sp)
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

    slli    t2, t2, 2                       # (mcause) * 4 = offset in vector table

dispatch_loop:
    la      t1, uclic_sw_irq_vector
    add     t1, t1, t2
    lw      t1, 0(t1)                       # load handler address from vector table
    jalr    ra, t1                          # call uclic_sw_irq_vector[iid]

    la      t0, M_MODE_IDC_BASE_ADDR
    lw      t2, IDC_CLAIMI_OFFSET(t0)       # claim next, complete previous (if claimed)
    srli    t2, t2, 14                      # (claimi >> 16) * 4 = offset in vector table

    bgtz    t2, dispatch_loop               # claimi is not zero -> handle claimed interrupt, otherwise recover trap context


dispatch_exit:
    lw      t6, 15 * 4(sp)                  # restore ra, t1-t6, a0-a7 from stack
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

    lw      t0, 16 * 4(sp)                  # DISABLE M-MODE INTERRUPTS

    la      t0, M_MODE_IDC_BASE_ADDR
    lw      zero, IDC_COMPLI_OFFSET(t0)     # complete interrupt

    lw      t0, 17 * 4(sp)
    csrw    mepc, t0
    lw      t0,  1 * 4(sp)

    addi    sp, sp, (4*32)
    mret
