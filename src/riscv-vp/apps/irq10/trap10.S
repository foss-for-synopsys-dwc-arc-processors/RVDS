.section    ".text"

.equ FRAME_SIZE, 96
.equ UCLIC_IDC_BASE,   0x40004000
.equ UCLIC_CLAIMI_OFF, 0x1C
.equ UCLIC_COMPLI_OFF, 0x10

.global     trap_entry
.extern     exc_vector_tab
.extern     irq_vector_tab

trap_entry:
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

    csrr    t0,   mcause
    sw      t0,   68(sp)
    csrr    t0,   mstatus
    sw      t0,   72(sp)
    csrr    t0,   mepc
    sw      t0,   76(sp)

    mv      a0,   sp                        # pass stack frame pointer to handler
    
    csrr    t0,   mcause
    bgez    t0,   exc_dispatch

ext_dispatch:

    la      t1,   UCLIC_IDC_BASE
    sw      t1,   80(sp)                
    la      t2,   irq_vector_tab
    sw      t2,   84(sp)
    
    
    lw      t0,   UCLIC_CLAIMI_OFF(t1)      # claim top / set threshold 

    li      t3,   0x400
    csrc    mstatush, t3                    # clear mstatush.MDT
    csrsi   mstatus, 8                      # global enable       
    
ext_loop:
    
    srli    t0,   t0,   14
    add     t0,   t2,   t0
    lw      t0,   0(t0)
    
    jalr    ra,   t0,   0

    lw      t1, 80(sp)
    lw      t2, 84(sp)
    
    lw      t0,   UCLIC_CLAIMI_OFF(t1)      # claim next if any at the same level / complete last 

    
    
    bnez    t0,   ext_loop                  # loop if non-zero (pending irq of the same level)

    li      t3,   0x400
    csrs    mstatush, t3                    # set mstatush.MDT (clears mstatus.MIE)
    # csrci   mstatus, 8                      # global disable

    lw      t0, UCLIC_COMPLI_OFF(t1)        # complete last
    j       trap_leave                      # go to context restore

exc_dispatch:

    slli    t0, t0, 2
    la      t1, exc_vector_tab
    add     t1, t1, t0
    lw      t1, 0(t1)

    jalr    ra, t1, 0
irq_tracepoint:                            # label used by trace, don't remove

trap_leave:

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

    addi    sp, sp, FRAME_SIZE

    mret
