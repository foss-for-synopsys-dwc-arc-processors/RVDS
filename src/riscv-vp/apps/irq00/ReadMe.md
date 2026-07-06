# irq00

Direct interrupt mode (`trap_init(0)`): single trap entry, software dispatch via `mcause`. Verifies the shared `trap.h` / uCLIC API.

## Build and run

```bash
cd src/riscv-vp/apps/irq00
make clean all
make run
```
