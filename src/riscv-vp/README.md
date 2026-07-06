# riscv-vp example applications

RV32I example apps for the RISC-V Virtual Platform simulator. Shared BSP code lives in `bsp/`; each app under `apps/<app>/` has its own `config.h`, sources, and Makefile.

## Build and run

From one app directory:

```bash
cd src/riscv-vp/apps/<app>
make clean all    # build <app>.elf
make run          # build and run on riscv-vp
make dbg          # simulator + GDB (localhost:1234)
make trs          # run + trace post-processing (instrumented apps)
```

Build or run all apps:

```bash
cd src/riscv-vp/apps
make clean all
make run
```

Toolchain: `/opt/riscv-gnu-toolchain` · Simulator: `~/Projects/riscv-vp/vp/build/bin/riscv-vp`

## Applications

| App | Description |
|-----|-------------|
| irq00 | Direct-mode trap and uCLIC API verification |
| irq01 | Vectored-mode trap and uCLIC API verification |
| irq10 | Nested-direct trap and uCLIC tests |
| irq11 | Nested-vectored trap and uCLIC prototype |
| irq1x | Nested-vectored with lowest-level chained interrupts |
| irq2t | Concurrent timer interrupt latency and performance test |

Per-app build notes: `apps/<app>/ReadMe.md`.
