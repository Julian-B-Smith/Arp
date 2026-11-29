#!/usr/bin/env python3
# Scratch measurement (not a gate): the blend's alternated A/B (D-041 / L0004 method). Each scenario runs in rotating order over
# several rounds, then the medians per (sr, block) are compared to the flag-off base of the same load. On a busy machine the RATIOS are
# the figure; absolute numbers are a busy machine's. For the idle absolute run D-060 owes, check the load column it prints per round.
# Usage: python3 docs/design/blend-ab.py <repo> [rounds=6] [reps=15] [out=ab.json]; AB_CLOCK=wall for the wall-clock pass.
# Needs build/bench (bash tools/core_bench.sh) and build/bench-blend (bash tools/core_bench.sh blend).
# Reconstructed 2026-11-29 from the session that ran it on 2026-11-05, and NOT yet run in this form; that run's data (ab2.json) was
# lost with the scratch directory, so traces/2026-11-05-blend-ab-busy.md's table is its only record.
# The estimate method (traces/2026-11-29-blend-verdict.md): scale these RATIOS by the idle figures. The absolute add column is valid
# only on an idle machine; on a busy one it is inflated by the machine's slowdown (about 2x on 2026-11-05).
import re, subprocess, sys, statistics, json, os

R = sys.argv[1]                     # repo root
ROUNDS = int(sys.argv[2]) if len(sys.argv) > 2 else 6
REPS = sys.argv[3] if len(sys.argv) > 3 else "15"
OUT = sys.argv[4] if len(sys.argv) > 4 else "ab.json"

BASES = {
    "B++": "WORST CASE B++ with randomness",
    "112": "WORST CASE for events per block with randomness",
}
TAIL = {"B++": "B++ with randomness", "112": "the 112-key ratchet 4 chord with randomness"}
VARIANTS = ["control, single-entry set", "4 heavy layers", "16 heavy layers",
            "moving puck, 16 heavy layers, weights change every block"]

def runs(path):
    soft = "_soft" if path == "two-word" else ""
    plain, blend = f"{R}/build/bench/arp_bench{soft}", f"{R}/build/bench-blend/arp_bench{soft}"
    jobs = []
    for b, name in BASES.items():
        jobs.append((f"{b} | flag off", plain, name))
        jobs.append((f"{b} | flag on, no set", blend, name))
        for v in VARIANTS:
            jobs.append((f"{b} | {v}", blend, f"BLEND {v}: {TAIL[b]}"))
    jobs.append(("B++ | tie-heavy peak", blend, "BLEND tie-heavy peak"))
    return jobs

row = re.compile(r"^\s+(\d+)\s+(\d+)\s+(\d+)\s+(\d+)\s+(\d+)\s+([\d.]+)\s+([\d.]+)\s+([\d.]+)\s+([\d.]+)\s+([\d.]+)")
CLOCK = ["--cpu-time"] if os.environ.get("AB_CLOCK", "cpu") == "cpu" else []   # AB_CLOCK=wall for the wall-clock pass

def load():
    return subprocess.run(["sysctl", "-n", "vm.loadavg"], capture_output=True, text=True).stdout.strip()

def one(binary, only):
    out = subprocess.run([binary, *CLOCK, "--reps", REPS, "--only", only], capture_output=True, text=True).stdout
    res, cur = {}, None
    for line in out.splitlines():
        if line.startswith("BLEND ") or line.startswith("WORST CASE"):
            cur = line if (only in line) else None
            continue
        m = row.match(line)
        if m and cur:
            sr, blk = int(m.group(1)), int(m.group(2))
            res[f"{sr}/{blk}"] = {"pct": float(m.group(7)), "maxdl": float(m.group(10)), "p99ns": int(m.group(4)), "ev": int(line.split()[-3])}
    if not res:
        raise SystemExit(f"no rows for {only!r} from {binary}")
    return res

data = {}
for path in ("native", "two-word"):
    jobs = runs(path)
    samples = {j[0]: {} for j in jobs}
    for r in range(ROUNDS):
        order = jobs[r % len(jobs):] + jobs[:r % len(jobs)]   # rotate, so no scenario always runs first or last
        if r % 2: order = order[::-1]
        for label, binary, only in order:
            for cfg, v in one(binary, only).items():
                samples[label].setdefault(cfg, []).append(v)
        print(f"{path}: round {r + 1}/{ROUNDS} done, load {load()}", flush=True)
    med = {lab: {cfg: {"pct": statistics.median(x["pct"] for x in vs), "maxdl": max(x["maxdl"] for x in vs), "p99ns": statistics.median(x["p99ns"] for x in vs), "ev": vs[0]["ev"]}
                 for cfg, vs in cf.items()} for lab, cf in samples.items()}
    data[path] = med

json.dump(data, open(OUT, "w"), indent=1)

for path, med in data.items():
    print(f"\n==== {path} (median %core over {ROUNDS} rounds; ratios against the flag-off base, same config) ====")
    for b in BASES:
        base = med[f"{b} | flag off"]
        for lab in [l for l in med if l.startswith(b + " |")]:
            ratios = [med[lab][c]["pct"] / base[c]["pct"] for c in base if c in med[lab] and base[c]["pct"] > 0]
            adds = [4 * (med[lab][c]["pct"] - base[c]["pct"]) for c in base if c in med[lab]]   # absolute add, x4: valid only on an idle machine
            worst = max(med[lab].items(), key=lambda kv: kv[1]["pct"])
            evd = [c for c in base if c in med[lab] and med[lab][c]["ev"] != base[c]["ev"]]   # heavy layers must match: 0 expected
            p99r = max(med[lab][c]["p99ns"] / base[c]["p99ns"] for c in base if c in med[lab])
            print(f"  {lab:70s} events differ in {len(evd)} configs | p99 ratio max x{p99r:.3f} | ratio median x{statistics.median(ratios):.3f} max x{max(ratios):.3f}"
                  f" | absolute add x4 (idle only) median {statistics.median(adds):+.3f} max {max(adds):+.3f} % | worst x4 {4 * worst[1]['pct']:.3f} % at {worst[0]}"
                  f" | slowest call {max(v['maxdl'] for v in med[lab].values()):.1f} % of its block")
