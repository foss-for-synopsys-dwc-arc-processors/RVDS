### @file   trap11.S
### @brief  Nested vectored mode exception dispatch (xtvec.MODE = 2'b11)
### @note   irq_vector_tab / exc_vector_tab are reserved in linker.ld.
###         External interrupts vector directly by IID - no ext_proxy.

.section    ".text"

.extern     exc_vector_tab

.global     exc_proxy

exc_proxy:
    csrr    t0, mcause
    andi    t0, t0, 0xF
    slli    t0, t0, 2
    la      t1, exc_vector_tab
    add     t1, t1, t0
    lw      t0, 0(t1)
    jalr    zero, 0(t0)
