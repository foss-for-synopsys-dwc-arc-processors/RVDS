#!/usr/bin/env python3
"""Analyze irq2t CALIBRATE trace - instructions retired per timer tick."""

import sys
from collections import Counter

from irq2t import parse_trace, parse_u32, u32_sub

U32_MASK = 0xFFFFFFFF


def instret_deltas(samples):
    """Consecutive instret deltas with 32-bit wrap."""
    return [u32_sub(samples[i + 1], samples[i]) for i in range(len(samples) - 1)]


def summarize_calibrate(meta, instret):
    config = meta.get("config", "")
    tm = parse_u32(meta, "Tm")
    n = len(instret)

    print(f"\n=== CALIBRATE ({n} M-timer instret samples) ===")
    if config and config != "CALIBRATE":
        print(f"  warning: trace config={config!r} (expected CALIBRATE)")

    if n < 2:
        print("  error: need at least 2 samples")
        return 1

    if tm is None or tm == 0:
        print("  error: missing or zero Tm in trace metadata")
        return 1

    deltas = instret_deltas(instret)
    total_inst = u32_sub(instret[-1], instret[0])
    total_ticks = (n - 1) * tm
    avg_delta = sum(deltas) / len(deltas)
    inst_per_tick = total_inst / total_ticks

    print(f"  Tm={tm} ticks per interrupt")
    print(f"  instret[0]..instret[-1]: {instret[0]} .. {instret[-1]}")
    print(f"  total retired: {total_inst} over {total_ticks} timer ticks")
    print(f"  delta min/mean/max: {min(deltas)} / {avg_delta:.1f} / {max(deltas)}")
    print(f"  instructions/tick (total): {inst_per_tick:.2f}")
    print(f"  instructions/tick (mean delta / Tm): {avg_delta / tm:.2f}")

    wraps = sum(1 for d in deltas if d > U32_MASK // 2)
    if wraps:
        print(f"  suspicious large deltas (possible 32-bit wrap): {wraps}")

    hist = Counter(deltas)
    start = min(hist)
    end = max(hist)
    print(f"  delta histogram ({start}..{end}, {len(hist)} distinct values):")
    for dt in range(start, end + 1):
        cnt = hist.get(dt, 0)
        if cnt:
            print(f"    {dt:8d} : {cnt:5d}")

    return 0


def main():
    path = sys.argv[1] if len(sys.argv) > 1 else "trace.log"
    meta, traces = parse_trace(path)

    if meta:
        print("metadata:", ", ".join(f"{k}={v}" for k, v in meta.items()))

    instret = traces["M"]
    if traces["S"]:
        print(f"note: ignoring {len(traces['S'])} S-timer samples")

    return summarize_calibrate(meta, instret)


if __name__ == "__main__":
    sys.exit(main())
