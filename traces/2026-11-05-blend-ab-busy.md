# 2026-11-05 — the blend's first alternated A/B (busy machine): event-matched layers, and what the ratios say

- **Queue item:** ROADMAP T-007 CPU step, criteria 4 and 5 (D-055, D-056). Origin: Arp lead session.
- **What changed:** `tests/core/bench.cpp` gains `heavyLayer` and three event-matched scenarios per base load
  (`4 heavy layers`, `16 heavy layers`, `moving puck, 16 heavy layers, ...`), flag-on and benchOnly like the rest of the family.
- **Why:** the first A/B (6 rounds, both paths) read every busy-layer variant CHEAPER than its base, x0.69-0.94 median.
  `busyLayer`'s probability below 100 and lighter ratchets play fewer notes than the base loads, so those variants could not
  bound the blend's cost, which criterion 4 asks for. A heavy layer is the base's own one-step pattern copied to 16 steps, set
  apart only by velocity: the events equal the base's in every configuration (checked: 0 of 20 differ per variant), so the
  difference from the base is the blend's cost.
- **Method (D-041, L0004):** each scenario run in rotating order, 6 rounds, `--reps 15 --cpu-time`, both int128 paths, flag-off
  `build/bench/arp_bench[_soft]` against flag-on `build/bench-blend/...`; median %core per (rate, block); ratio to the flag-off
  base in the same configuration. The driver is a scratch script, not a gate. **Machine load 12-77 throughout: the ratios are the
  result; the absolute figures are a busy machine's and are NOT quotable.**
- **Result (ratio to the flag-off base: median over 20 configurations, then the worst one):**

| | native B++ | native 112-chord | two-word B++ | two-word 112-chord |
|---|---|---|---|---|
| flag on, no set (the noise floor: same work) | x0.996 / x1.100 | x0.971 / x1.070 | x1.065 / x1.131 | x0.994 / x1.148 |
| single-entry set | x1.043 / x1.099 | x0.970 / x1.024 | x1.044 / x1.141 | x1.024 / x1.138 |
| 4 heavy layers | x1.040 / x1.152 | x0.950 / x1.035 | x0.915 / x1.072 | x1.058 / x1.196 |
| 16 heavy layers | x1.051 / x1.104 | x1.005 / x1.061 | x0.975 / x1.147 | **x1.150 / x1.277** |
| moving puck, 16 heavy | x1.044 / x1.139 | x1.020 / x1.097 | x1.022 / x1.131 | x1.101 / x1.204 |

- **Reading:** the noise floor's worst is x1.07-1.15, so most variants are within noise. One stands out: **16 heavy layers on
  the two-word 112-chord, median x1.15**, the moving puck there x1.10. The tie-heavy case plays few notes; its p99 block is
  under half the base's (x0.42-0.44), so the look-ahead's peak is not the binding cost; its "slowest call" (up to 118 % of a
  192 kHz / 16 block) is preemption on a busy machine, as every scenario's is (base: 71-81 %).
- **What it implies, as an estimate only:** the idle worst for the two-word 112-chord with randomness is 1.91 % x4 (1.97 % in
  the CPU-time pass, D-042). Times x1.10-1.15 gives about **2.1-2.3 %, over the 2 % slice** on that path; native (1.72 % x
  about 1.0-1.05) and B++ fit. The noise is the size of the effect, so this needs the idle run before it is a verdict.
- **Not done:** the idle absolute run (criterion 5's second half), the staggered-flip session (criterion 7), the verdict
  (criterion 6).
- **Verify:** `./verify fast` on the committed tree (recorded in `.harness/last-verify.json`).
