### @file   trap.S
### @brief  Weak trap dispatch stubs (apps override from trapXX.S)

.section    ".text"

.extern     _semihost_halt

.weak       trap_entry
.global     trap_entry
.weak       exc_proxy
.global     exc_proxy
.weak       ext_proxy
.global     ext_proxy
.weak       chain_proxy
.global     chain_proxy

trap_entry:
exc_proxy:
ext_proxy:
chain_proxy:
    li      a0, 0
    li      a1, -1
    j       _semihost_halt
