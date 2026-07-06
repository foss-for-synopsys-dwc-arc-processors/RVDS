### @file   trap2t.S
### @brief  Nested vectored exception proxy and lowest-level chain proxy
### @note   chain_proxy inherits ext_dispatch/ext_loop/trap_leave from irq10/trap10.S.
###         Nested vectored HW claims before vectoring - first IID from mcause,
###         subsequent IIDs from claimi in the dispatch loop.

.section    ".text"

.equ FRAME_SIZE, 96
.equ UCLIC_IDC_BASE,   0x40004000
.equ UCLIC_CLAIMI_OFF, 0x1C
.equ UCLIC_COMPLI_OFF, 0x10

.extern     exc_vector_tab
.extern     chain_vector_tab

.global     exc_proxy
.global     chain_proxy

    .option push
    .option norelax
exc_proxy:
    csrr    tp, mcause
    slli    tp, tp, 2
    addi    tp, tp, %lo(exc_vector_tab)
    lw      tp, 0(tp)
    jr      tp
    .option pop

chain_proxy:
    addi    sp,   sp,   -FRAME_SIZE

    sw      ra,   0(sp)
    sw      t0,   8(sp)
    sw      t1,   12(sp)
    sw      t2,   16(sp)
    sw      t3,   20(sp)
    sw      t4,   24(sp)
    sw      t5,   28(sp)
    sw      t6,   32(sp)
    sw      a0,   36(sp)
    sw      a1,   40(sp)
    sw      a2,   44(sp)
    sw      a3,   48(sp)
    sw      a4,   52(sp)
    sw      a5,   56(sp)
    sw      a6,   60(sp)
    sw      a7,   64(sp)

    # csrr    t0,   mcause
    # sw      t0,   68(sp)
    csrr    t0,   mstatus
    sw      t0,   72(sp)
    csrr    t0,   mepc
    sw      t0,   76(sp)

    mv      a0,   sp

    la      t1,   UCLIC_IDC_BASE
    sw      t1,   80(sp)
    la      t2,   chain_vector_tab
    sw      t2,   84(sp)

    # lw      t0,   68(sp)                    # IID claimed by HW (nested vectored mcause)
    # andi    t0,   t0,   0x3FF
    csrr    t0,   mcause
    sw      t0,   68(sp)
    slli    t0,   t0,   2                   # byte offset into chain_vector_tab

    li      t3,   0x400
    csrc    mstatush, t3
    csrsi   mstatus, 8

chain_loop:
    add     t4,   t2,   t0
    lw      t0,   0(t4)

    jalr    ra,   t0,   0

    lw      t1,   80(sp)
    lw      t2,   84(sp)

    lw      t0,   UCLIC_CLAIMI_OFF(t1)      # claim next same-level interrupt

    beqz    t0,   chain_done
    srli    t0,   t0,   14
    j       chain_loop

chain_done:
    li      t3,   0x400
    csrs    mstatush, t3

    lw      t0,   UCLIC_COMPLI_OFF(t1)
    j       chain_leave

chain_leave:
    lw      t0,   76(sp)
    csrw    mepc, t0
    lw      t0,   72(sp)
    csrw    mstatus, t0

    lw      ra,   0(sp)
    lw      t0,   8(sp)
    lw      t1,   12(sp)
    lw      t2,   16(sp)
    lw      t3,   20(sp)
    lw      t4,   24(sp)
    lw      t5,   28(sp)
    lw      t6,   32(sp)
    lw      a0,   36(sp)
    lw      a1,   40(sp)
    lw      a2,   44(sp)
    lw      a3,   48(sp)
    lw      a4,   52(sp)
    lw      a5,   56(sp)
    lw      a6,   60(sp)
    lw      a7,   64(sp)

    addi    sp,   sp,   FRAME_SIZE

    mret
