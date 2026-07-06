# irq01

Vectored interrupt mode (`trap_init(1)`): exception and external-interrupt proxy dispatch. Verifies the shared `trap.h` / uCLIC API.

## Build and run

```bash
cd src/riscv-vp/apps/irq01
make clean all
make run
```
