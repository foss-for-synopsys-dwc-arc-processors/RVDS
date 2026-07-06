#!/usr/bin/env python3
"""Visualize function-call trace from trace.csv."""

import csv
import sys

TRACE_EXIT = 0xFFFFFFFF


def load_symbols(path):
    sym = {}
    irq_tracepoint = None
    with open(path) as f:
        for line in f:
            parts = line.strip().split(None, 2)
            if len(parts) >= 3:
                addr = int(parts[0], 16)
                name = parts[2]
                sym[addr] = name
                if name == 'irq_tracepoint':
                    irq_tracepoint = addr
    return sym, irq_tracepoint


def parse_csv(path):
    entries = []
    with open(path) as f:
        for row in csv.DictReader(f):
            entries.append({
                'event': int(row['event'], 0),
                'func': int(row['func'], 16),
                'caller': int(row['caller'], 16),
                'ts': int(row['timestamp']),
            })
    return entries


def is_trap_handler(mcause, caller, irq_tracepoint):
    if irq_tracepoint is not None and caller == irq_tracepoint:
        return True
    return mcause != 0


def analyze(entries, sym, irq_tracepoint=None):
    summary = {}
    roots = []
    stack = []

    for e in entries:
        addr = e['func']
        name = sym.get(addr, f"0x{addr:08X}")

        if e['event'] != TRACE_EXIT:
            is_trap = is_trap_handler(e['event'], e['caller'], irq_tracepoint)
            trap_depth = (sum(1 for n in stack if n.get('is_trap')) + 1) if is_trap else 0

            node = {
                'func': addr,
                'name': name,
                'enter': e['ts'],
                'child_cyc': 0,
                'childs': [],
                'is_trap': is_trap,
                'trap_depth': trap_depth,
                'mcause': e['event'],
                'exited': False,
            }
            if stack:
                stack[-1]['childs'].append(node)
            else:
                roots.append(node)
            stack.append(node)
        else:
            if not stack or stack[-1]['func'] != addr:
                continue
            node = stack.pop()
            elapsed = e['ts'] - node['enter']
            excl = elapsed - node['child_cyc']

            node['elapsed'] = elapsed
            node['excl'] = excl
            node['exited'] = True

            s = summary.setdefault(addr, {'name': name, 'incl': 0, 'excl': 0, 'cnt': 0})
            s['incl'] += elapsed
            s['excl'] += excl
            s['cnt'] += 1

            if stack:
                stack[-1]['child_cyc'] += elapsed

    return roots, summary


_BLUE = '\033[34m'
_RESET = '\033[0m'


def show_tree_braces(nodes, indent=0):
    for n in nodes:
        if not n.get('exited'):
            continue
        prefix = "    " * indent
        label = n['name']
        if n.get('is_trap'):
            label = f"[{n['trap_depth']}] {label}"
            label = f"{_BLUE}{label}{_RESET}"
        if n['childs']:
            print(f"{prefix}{label} {{")
            show_tree_braces(n['childs'], indent + 1)
            print(f"{prefix}}}")
        else:
            print(f"{prefix}{label} {{}}")


def show_summary(summary):
    print()
    for addr, s in sorted(summary.items(), key=lambda x: x[1]['incl'], reverse=True):
        print(f"  {s['name']}: {s['incl']:>6}/{s['excl']:<6}  ({s['cnt']}x)")


def main():
    if len(sys.argv) < 2:
        print("usage: trace.py <symfile>")
        sys.exit(1)

    sym, irq_tracepoint = load_symbols(sys.argv[1])
    entries = parse_csv("trace.csv")

    if not entries:
        print("(trace.csv empty or not found)")
        return

    tree, summary = analyze(entries, sym, irq_tracepoint)

    if tree:
        print()
        show_tree_braces(tree)
    if summary:
        print("\nPer-function summary:")
        show_summary(summary)


if __name__ == "__main__":
    main()
