# irq2t

Concurrent timer interrupt performance test: two hardware timers with slightly different periods record handler timestamps for offline latency analysis.

## Build and run

```bash
cd src/riscv-vp/apps/irq2t
make CONFIG=NESTED_VECTORED clean all run
```

Other configurations: `DIRECT`, `NESTED_DIRECT`, `VECTORED`, `NESTED_VECTORED`, `MIXED`, `CALIBRATE` (default `CONFIG` is `NESTED_VECTORED`).

Run and analyze:

```bash
make CONFIG=NESTED_VECTORED analyze
# or, after a manual run:
python3 ../../../../etc/irq2t.py trace.log
```

CALIBRATE output:

```bash
make CONFIG=CALIBRATE clean run
python3 ../../../../etc/irq2t_calibrate.py trace.log
```
