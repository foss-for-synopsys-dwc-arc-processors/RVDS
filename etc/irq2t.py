#!/usr/bin/env python3
"""Analyze irq2t timer interrupt trace dump."""

import math
import sys
from collections import Counter

U32_MASK = 0xFFFFFFFF


def u32(value):
    return value & U32_MASK


def u32_sub(a, b):
    return u32(a - b)


def parse_trace(path):
    meta = {}
    traces = {"M": [], "S": []}
    section = None
    expect = 0

    with open(path, errors="replace") as f:
        for line in f:
            line = line.replace("\x00", "").strip()
            if not line or line.startswith("#"):
                if line.startswith("# irq2t trace"):
                    parts = line.split()
                    for p in parts:
                        if "=" in p:
                            k, v = p.split("=", 1)
                            meta[k] = v
                continue
            if line in ("M", "S"):
                section = line
                expect = None
                continue
            if line.startswith("M ") or line.startswith("S "):
                parts = line.split()
                section = parts[0]
                expect = int(parts[1], 0)
                continue
            try:
                val = int(line, 0)
            except ValueError:
                continue
            if expect is None:
                expect = val
                continue
            if section and len(traces[section]) < expect:
                traces[section].append(val)

    return meta, traces


def parse_u32(meta, key):
    if key not in meta:
        return None
    return int(meta[key], 0)


def fire_times(timecmp0, interval, count):
    """Recover compare-match times: cmp[i] = timecmp0 + i * interval."""
    cmp = timecmp0
    fires = []
    for _ in range(count):
        fires.append(cmp)
        cmp = u32(cmp + interval)
    return fires


def is_catchup(lat, interval):
    """Pending IRQ delivered after compare was already in the past."""
    return lat >= interval


def steady_latencies(timestamps, timecmp0, interval):
    fires = fire_times(timecmp0, interval, len(timestamps))
    lats = [u32_sub(ts, fire) for ts, fire in zip(timestamps, fires)]
    steady = []
    catchup = 0
    for i, lat in enumerate(lats):
        if is_catchup(lat, interval):
            catchup += 1
            continue
        if i > 0 and u32_sub(timestamps[i], timestamps[i - 1]) < interval // 2:
            catchup += 1
            continue
        steady.append(lat)
    return lats, steady, catchup


def wrap_count(samples):
    return sum(1 for i in range(1, len(samples)) if samples[i] < samples[i - 1])


def histogram_bounds(hist):
    """Last zero before first hit through first zero after last hit."""
    hits = [k for k, v in hist.items() if v > 0]
    if not hits:
        return None, None
    return min(hits) - 1, max(hits) + 1


def bar_len_scaled(cnt, max_cnt, min_positive, bar_width=40):
    """Bar length for skewed count data.

    Linear when the dynamic range is small; sqrt otherwise. Square-root
    scaling is standard for frequency/count histograms with moderate
    right skew (variance grows with mean).
    """
    if cnt <= 0 or max_cnt <= 0:
        return 0
    ratio = max_cnt / max(min_positive, 1)
    if ratio <= 4:
        return round(cnt / max_cnt * bar_width)
    return round(math.sqrt(cnt) / math.sqrt(max_cnt) * bar_width)


def print_histogram(hist, bar_width=40, label="latency"):
    """Per-latency count histogram; bar length scaled, count column is exact."""
    if not hist:
        return

    start, end = histogram_bounds(hist)
    if start is None:
        return

    counts = [hist.get(dt, 0) for dt in range(start, end + 1)]
    positive = [c for c in counts if c > 0]
    max_cnt = max(positive) if positive else 0
    min_positive = min(positive) if positive else 1
    ratio = max_cnt / min_positive if positive else 1
    scale = "linear" if ratio <= 4 else "sqrt"

    print(
        f"  {label} histogram ({scale} bar scale; "
        f"counts shown exactly):"
    )
    for dt in range(start, end + 1):
        cnt = hist.get(dt, 0)
        bar_len = bar_len_scaled(cnt, max_cnt, min_positive, bar_width)
        bar = "#" * bar_len
        print(f"    {dt:8d} : {cnt:5d} {bar}")


def summarize(name, samples, timecmp0, interval):
    print(f"\n=== {name} ({len(samples)} samples) ===")
    if not samples:
        print("  (empty)")
        return

    if timecmp0 is None:
        print("  error: missing initial timecmp in trace metadata")
        return

    fires = fire_times(timecmp0, interval, len(samples))
    lats, steady_lats, catchup = steady_latencies(samples, timecmp0, interval)
    wraps = wrap_count(fires)

    print(f"  timecmp0={timecmp0} interval={interval}")
    print(f"  fire[0]..fire[-1]: {fires[0]} .. {fires[-1]}")
    print(f"  time[0]..time[-1]: {samples[0]} .. {samples[-1]}")
    print(f"  32-bit fire-time wraps: {wraps}")
    if catchup:
        print(
            f"  catch-up samples (latency >= interval): {catchup} "
            f"(excluded from latency stats/histogram)"
        )
    if steady_lats:
        print(
            f"  latency min/mean/max: "
            f"{min(steady_lats)} / {sum(steady_lats) / len(steady_lats):.1f} / "
            f"{max(steady_lats)}"
        )
        print_histogram(Counter(steady_lats), label="latency")
    else:
        print("  latency: no steady-state samples")


def parse_timecmp0(meta):
    if "timecmp0" in meta:
        return parse_u32(meta, "timecmp0")
    return parse_u32(meta, "mtimecmp0")


def signed_slip_phase(index, tm, ts):
    """Signed S-vs-M fire slip at the i-th M beat; initial offset is zero."""
    raw = (index * (ts - tm)) % ts
    if raw > ts // 2:
        raw -= ts
    return raw


def nearest_handler_phases(m_ts, s_ts):
    """For each M handler timestamp, signed delta to nearest S handler timestamp."""
    if not m_ts or not s_ts:
        return []

    phases = []
    j = 0
    for mt in m_ts:
        while j + 1 < len(s_ts) and abs(s_ts[j + 1] - mt) <= abs(s_ts[j] - mt):
            j += 1
        phases.append(s_ts[j] - mt)
    return phases


def cross_phase(traces, meta):
    m = traces["M"]
    s = traces["S"]
    n = min(len(m), len(s))
    if n == 0:
        return

    tm = parse_u32(meta, "Tm")
    ts = parse_u32(meta, "Ts")
    if None in (tm, ts):
        return

    print(f"\n=== cross-source phase ({n} M beats) ===")

    fire_slips = [signed_slip_phase(i, tm, ts) for i in range(n)]
    print(
        f"  fire slip min/mean/max: "
        f"{min(fire_slips)} / {sum(fire_slips) / n:.1f} / {max(fire_slips)}"
    )
    print(f"  S fire before M fire (slip < 0): {sum(1 for p in fire_slips if p < 0)}")

    handler_slips = nearest_handler_phases(m[:n], s[:n])
    if handler_slips:
        hn = len(handler_slips)
        print(
            f"  handler slip min/mean/max: "
            f"{min(handler_slips)} / {sum(handler_slips) / hn:.1f} / {max(handler_slips)}"
        )
        print(
            f"  S handler before M (slip < 0): "
            f"{sum(1 for p in handler_slips if p < 0)}"
        )


def main():
    path = sys.argv[1] if len(sys.argv) > 1 else "irq2t_trace.txt"
    meta, traces = parse_trace(path)

    if meta:
        print("metadata:", ", ".join(f"{k}={v}" for k, v in meta.items()))

    tm = parse_u32(meta, "Tm")
    ts = parse_u32(meta, "Ts")
    timecmp0 = parse_timecmp0(meta)
    summarize("M-timer", traces["M"], timecmp0, tm)
    summarize("S-timer", traces["S"], timecmp0, ts)
    cross_phase(traces, meta)


if __name__ == "__main__":
    main()
