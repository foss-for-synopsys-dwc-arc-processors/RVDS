### @file   trap01.S
### @brief  Vectored mode trap dispatch (xtvec.MODE = 2'b01)
### @note   irq_vector_tab / exc_vector_tab are reserved in linker.ld.
###         App config.h TRAP_*_VECTOR_SIZE may use a subset only.

.section    ".text"

.equ UCLIC_CLAIMI_OFF,   0x1C

.extern     exc_vector_tab

.global     exc_proxy
.global     ext_proxy

exc_proxy:
    csrr    t0, mcause
    andi    t0, t0, 0xF
    slli    t0, t0, 2
    la      tp, exc_vector_tab
    add     tp, tp, t0
    jr      tp

ext_proxy:
    csrr    tp, mscratch
    lw      tp, UCLIC_CLAIMI_OFF(tp)
    srli    tp, tp, 14
    jr      tp
