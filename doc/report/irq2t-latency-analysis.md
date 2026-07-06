# irq2t — Interrupt Handling Mode Latency Comparison

Four `irq2t` configurations on **riscv-vp**, measuring interrupt delivery latency for two concurrent hardware timers. Generated 2026-07-06:

```bash
cd src/riscv-vp/apps/irq2t
make CONFIG=<CONFIG_NAME> clean analyze
```

Analysis: [`etc/irq2t.py`](../../etc/irq2t.py) on semihosted `trace.log`.

## Test setup

| Parameter | Value |
|-----------|-------|
| Platform | riscv-vp (SystemC simulator) |
| Trap mode | Always `trap_init(3)` (nested-vectored `mtvec`) |
| M-timer | CLINT `mtimecmp`, major IRQ 7, period **Tm = 120** |
| S-timer | `stimecmp` (Sstc), major IRQ 5, period **Ts = 121** |
| Trace size | 4096 samples per buffer |
| Main thread | Tight polling loop (no `wfi`) |
| Latency unit | `time` CSR ticks (handler timestamp − expected compare-match time) |

Timer periods are **120 / 121 ticks** (`IRQ2T_TM_INTERVAL` in [`config.h`](../../src/riscv-vp/apps/irq2t/config.h)). Chained handler delivery is ~17 ticks; the longer period keeps that below ~15% of `Tm` and avoids catch-up contamination in steady-state stats.

`CONFIG` selects **handler type and uCLIC IRQ level**, not `mtvec` mode. Catch-up samples (latency ≥ interval) are excluded from steady-state statistics.

### Measurement resolution

The `time` CSR advances in discrete steps. `CALIBRATE` reports **2.72 instructions/tick** (mean `instret` delta per 120-tick M-timer period). One tick ≈ one core cycle on this target.

| Reported latency (ticks) | Upper bound (cycles) |
|-------------------------:|---------------------:|
| *N* | < 2.72 × (*N* + 1) ≈ 3 × (*N* + 1) |

## Configurations

| Config | Handler style | M-timer | S-timer | Preemption |
|--------|---------------|---------|---------|------------|
| `DIRECT` | Chained (direct-equivalent) | L7 | L7 | None (same level) |
| `NESTED_DIRECT` | Chained | L6 | L7 | M preempts S |
| `VECTORED` | Vectored | L2 | L2 | None (same level) |
| `NESTED_VECTORED` | Vectored | L6 | L7 | M preempts S |

## Summary

### Steady-state latency (time CSR ticks)

| Config | M min | M mean | M max | S min | S mean | S max |
|--------|------:|-------:|------:|------:|-------:|------:|
| `DIRECT` | 3 | 17.5 | 31 | 3 | 17.5 | 31 |
| `NESTED_DIRECT` | 16 | 18.8 | 32 | 16 | 28.2 | 55 |
| `VECTORED` | 4 | 5.0 | 17 | 4 | 5.2 | 19 |
| `NESTED_VECTORED` | 6 | 6.8 | 12 | 6 | 8.9 | 25 |

`NESTED_DIRECT` M-timer: 34 catch-up samples excluded.

### Cross-source phase (all configs)

| Config | Fire slip (min / mean / max) | Handler slip (min / mean / max) |
|--------|------------------------------|----------------------------------|
| `DIRECT` | −60 / 0.3 / 60 | −60 / 0.3 / 60 |
| `NESTED_DIRECT` | −60 / 0.3 / 60 | −60 / 9.6 / 60 |
| `VECTORED` | −60 / 0.3 / 60 | −60 / 0.8 / 61 |
| `NESTED_VECTORED` | −60 / 0.3 / 60 | −60 / 2.9 / 61 |

Fire slip is identical across configs (determined by `Ts = Tm + 1`). Handler slip mean increases with nested preemption: 0.3 → 2.9 (vectored) and 0.3 → 9.6 (chained).

### Observations

Facts that follow directly from the measurements above:

- **Same level, chained vs vectored:** `VECTORED` mean latency is lower than `DIRECT` for both M (5.0 vs 17.5) and S (5.2 vs 17.5).
- **Same level, chained:** M and S means are equal (17.5); histograms peak at latency 17 for both.
- **Nested vs same level, chained:** S mean rises from 17.5 to 28.2; S max from 31 to 55. M min rises from 3 to 16.
- **Nested vs same level, vectored:** S mean rises from 5.2 to 8.9; S max from 19 to 25. M mean rises from 5.0 to 6.8.
- **`NESTED_DIRECT` S-timer:** 529 samples (13.0%) at latency 55; no samples at 56.
- **`DIRECT` and `VECTORED`:** zero catch-up exclusions. `NESTED_DIRECT` is the only config with catch-up samples (34 on M).

## Per-configuration results

Histograms copied verbatim from `irq2t.py`. Bar length: **linear** when count ratio ≤ 4, else **sqrt**; counts are exact.

### `DIRECT` — chained, same level (L7 / L7)

```
=== M-timer (4096 samples) ===
  latency min/mean/max: 3 / 17.5 / 31
  latency histogram (sqrt bar scale; counts shown exactly):
           2 :     0 
           3 :    23 ####
           4 :    34 #####
           5 :    34 #####
           6 :    23 ####
           7 :    45 ######
           8 :    22 ####
           9 :    44 #####
          10 :    33 #####
          11 :    33 #####
          12 :    33 #####
          13 :    22 ####
          14 :    44 #####
          15 :    33 #####
          16 :    90 ########
          17 :  2338 ########################################
          18 :   550 ###################
          19 :    44 #####
          20 :   101 ########
          21 :    56 ######
          22 :    66 #######
          23 :    79 #######
          24 :    22 ####
          25 :   100 ########
          26 :    58 ######
          27 :    56 ######
          28 :    11 ###
          29 :    35 #####
          30 :    56 ######
          31 :    11 ###
          32 :     0 

=== S-timer (4062 samples) ===
  latency min/mean/max: 3 / 17.5 / 31
  latency histogram (sqrt bar scale; counts shown exactly):
           2 :     0 
           3 :    12 ###
           4 :    33 #####
           5 :    34 #####
           6 :    46 ######
           7 :    22 ####
           8 :    45 ######
           9 :    34 #####
          10 :    23 ####
          11 :    45 ######
          12 :    24 ####
          13 :    44 ######
          14 :    23 ####
          15 :    56 ######
          16 :    81 ########
          17 :  2287 ########################################
          18 :   550 ####################
          19 :    68 #######
          20 :    79 #######
          21 :    57 ######
          22 :    68 #######
          23 :    68 #######
          24 :    79 #######
          25 :    57 ######
          26 :    68 #######
          27 :    34 #####
          28 :    34 #####
          29 :    12 ###
          30 :    56 ######
          31 :    23 ####
          32 :     0 
```

---

### `NESTED_DIRECT` — chained, M preempts S (L6 / L7)

```
=== M-timer (4096 samples) ===
  latency min/mean/max: 16 / 18.8 / 32
  catch-up samples (latency >= interval): 34 (excluded from latency stats/histogram)
  latency histogram (sqrt bar scale; counts shown exactly):
          15 :     0 
          16 :    71 #######
          17 :  2439 ########################################
          18 :   749 ######################
          19 :     0 
          20 :    67 #######
          21 :   101 ########
          22 :    67 #######
          23 :   100 ########
          24 :    34 #####
          25 :    33 #####
          26 :   101 ########
          27 :   100 ########
          28 :    33 #####
          29 :    68 #######
          30 :    33 #####
          31 :    33 #####
          32 :    33 #####
          33 :     0 

=== S-timer (4062 samples) ===
  latency min/mean/max: 16 / 28.2 / 55
  latency histogram (sqrt bar scale; counts shown exactly):
          15 :     0 
          16 :    69 ########
          17 :  1733 ########################################
          18 :   474 #####################
          19 :    35 ######
          20 :    33 ######
          21 :    34 ######
          22 :    34 ######
          23 :    35 ######
          24 :    33 ######
          25 :    35 ######
          26 :    33 ######
          27 :    34 ######
          28 :     1 #
          29 :    66 ########
          30 :    35 ######
          31 :    33 ######
          32 :    35 ######
          33 :    33 ######
          34 :    35 ######
          35 :    35 ######
          36 :     0 
          37 :    67 ########
          38 :    35 ######
          39 :    33 ######
          40 :    34 ######
          41 :    35 ######
          42 :    33 ######
          43 :    34 ######
          44 :    34 ######
          45 :    35 ######
          46 :     0 
          47 :    67 ########
          48 :    35 ######
          49 :    34 ######
          50 :    33 ######
          51 :    35 ######
          52 :    34 ######
          53 :    34 ######
          54 :    67 ########
          55 :   529 ######################
          56 :     0 
```

---

### `VECTORED` — vectored, same level (L2 / L2)

```
=== M-timer (4096 samples) ===
  latency min/mean/max: 4 / 5.0 / 17
  latency histogram (sqrt bar scale; counts shown exactly):
           3 :     0 
           4 :  2557 ########################################
           5 :  1153 ###########################
           6 :    42 #####
           7 :    29 ####
           8 :    30 ####
           9 :    34 #####
          10 :    32 ####
          11 :    35 #####
          12 :    28 ####
          13 :    33 #####
          14 :    32 ####
          15 :    32 ####
          16 :    41 #####
          17 :    18 ###
          18 :     0 

=== S-timer (4062 samples) ===
  latency min/mean/max: 4 / 5.2 / 19
  latency histogram (sqrt bar scale; counts shown exactly):
           3 :     0 
           4 :  2271 ########################################
           5 :  1346 ###############################
           6 :    34 #####
           7 :    35 #####
           8 :    34 #####
           9 :    35 #####
          10 :    32 #####
          11 :    34 #####
          12 :    34 #####
          13 :    36 #####
          14 :    34 #####
          15 :    32 #####
          16 :    33 #####
          17 :    33 #####
          18 :    37 #####
          19 :     2 #
          20 :     0 
```

---

### `NESTED_VECTORED` — vectored, M preempts S (L6 / L7)

```
=== M-timer (4096 samples) ===
  latency min/mean/max: 6 / 6.8 / 12
  latency histogram (sqrt bar scale; counts shown exactly):
           5 :     0 
           6 :  1633 ###################################
           7 :  2166 ########################################
           8 :    55 ######
           9 :    71 #######
          10 :    63 #######
          11 :    70 #######
          12 :    38 #####
          13 :     0 

=== S-timer (4062 samples) ===
  latency min/mean/max: 6 / 8.9 / 25
  latency histogram (sqrt bar scale; counts shown exactly):
           5 :     0 
           6 :  1397 ###################################
           7 :  1864 ########################################
           8 :    32 #####
           9 :    37 ######
          10 :    30 #####
          11 :    38 ######
          12 :    31 #####
          13 :    36 ######
          14 :    34 #####
          15 :    34 #####
          16 :    34 #####
          17 :    31 #####
          18 :    38 ######
          19 :    32 #####
          20 :    35 #####
          21 :    38 ######
          22 :    29 #####
          23 :    41 ######
          24 :    97 #########
          25 :   154 ###########
          26 :     0 
```

## Reproduction

```bash
cd src/riscv-vp/apps/irq2t

for cfg in DIRECT NESTED_DIRECT VECTORED NESTED_VECTORED; do
    make CONFIG=$cfg clean analyze
done

make CONFIG=CALIBRATE clean run
python3 ../../../../etc/irq2t_calibrate.py trace.log
```
