# Optional per-key randomize bounds — design, revision 2

> **Origin.** Arp lead session, 2026-11-05, for ROADMAP T-007 ("horde's seq 14", step 2), D-057 and D-058.
> horde asked for them in seq 14 (`integrations/hypersaw/response-preset-format-and-randomize.md`,
> Q2: "please add the optional per-key bounds, clamped to the legal range"; their ADR-318 ruling 2
> has a randomization profile hold "each parameter's home and bounds").
>
> **Status: DRAFT, revision 2.** Revision 1 drew a REWORK from a critic (2026-11-05): its `steps` rule left no
> step size to pick for 5–8 passes. The human ruled the four questions that raised (D-058). SPEC §15 is not
> yet amended; `spec/` is pinned, so the amendment and its re-pin are the human's gate, as is `Request`'s new
> field (a public interface, also horde's copy-in, B578/B586, and the lab's `arpRandomize`).

## 1. What it is

A randomization profile can give any of nine numeric settings its own range. That range stands in
for Arp's built-in band (`spec/randomize.json` `keys[].band`) on that click. With no bound given,
`randomize` is byte-identical to today's for every input (RZ1's digest is unchanged), and a bound
equal to the built-in band is byte-identical too.

## 2. The rules

- **Which keys (D-057):** the nine with a band: `step_time_us`, `steps`, `gate`, `swing`, `vel_fixed`,
  `vel_random`, `gate_random`, `random_curve`, `repeats`. A bound on any other key is ignored.
- **Replace, capped by the legal range (D-057):** a bound replaces the key's band, clamped into
  `spec/params.json`'s legal range, so a profile may widen as well as narrow. Each end is clamped, then a
  reversed pair is swapped (the lead's default). A bound wholly outside the range collapses to one end
  (gate 300–400 is 200–200).
- **A bound limits where a NEW value lands (D-057, D-058).** Two values may still appear outside it:
  - **home**, the bell's centre, through chaos 0 and the keep test (§15.4, §15.5), so §15.9 holds with any
    bounds. It is added as one extra candidate, not by stretching the range (`bellRange`,
    `core/src/randomize.cpp:178`);
  - **`cur`'s own value,** where §15.6 and §15.7 admit it today (`repeats`, and `steps` under a locked size),
    because keeping a value is not a new draw.
  **Must change stays inside the bound (D-058):** its moves never go to home or any value outside the bound.
  A unit with no move inside its bound is not movable, and must change moves the next unit (§15.8), or
  reports `nothingToDraw`.
- **Same bell width (D-057):** `s8` is still computed over the full ladder's length `n` (§15.5); the bound
  only removes candidates. So at low chaos a bound far from home draws nothing new (gate home 80, bound
  150–200, chaos 250: every candidate in the bound weighs 0, the result is home), and a `step_time_us`
  bound that holds no ladder rung acts as a lock. Both are the ruling working, and SPEC and horde's notice
  say so.
- **Locks win over bounds,** and **a bound never changes liveness** (§15.3).

## 3. Per key

| key | built-in band | a bound's legal cap | rule |
|---|---|---|---|
| `gate`, `swing`, `vel_fixed`, `vel_random`, `gate_random`, `random_curve` | as `randomize.json` | `params.json`'s range | `bellRange` with the bound as its band |
| `step_time_us` | 40,000–1,000,000 µs | 10,000–2,000,000 µs | ladder rungs inside the bound; home off the ladder keeps §15.5's nearest-rung rule |
| `repeats` | 1–8 | 1–16 | the admitted set is `{cur} ∪ [max(cur + 1, lo) … hi] ∪ {home, if home is 0 or above cur}`. A bound never draws 0 ("never stops", D-058): `lo` is read as at least 1, which has no effect, since every new draw is above `cur ≥ 1`. Must change: the lowest count in `[max(cur + 1, lo) … hi]` (the only admitted moves inside the bound, since counts go up and home is a move only inside the bound); none there, not movable |
| `steps` | 0–3 | 0–8, limited as §4 | §4 |

## 4. `steps` (D-057 answer 5, as amended by D-058)

**Why it is limited.** The size tables' smallest intervals are 5 semitones and 3 degrees
(`randomize.json` `intervals.transposition`), and the span bound is 24 semitones or 14 degrees. So a newly
drawn count fits a size only up to **`maxFit` = 4**: 4 × 5 = 20 and 4 × 3 = 12 fit, while 5 × 5 = 25 and
5 × 3 = 15 do not. `maxFit` is derived from the data (the largest `v` for which every lit unit's table holds
a size with `|v × size|` within the bound), never hard-coded, so it follows the tables if they change.

**The rules:**
- **A newly drawn count** may reach `min(hi, maxFit)` with `step_size` unlocked. With `step_size` locked,
  today's rule decides: only counts whose span with `cur.step_size` is within the bound, so a locked +3
  semitones reaches 8. A drawn count gets its unit by §15.6 step 2 and its size by step 3, from the table
  within the span bound, as 1–3 do today.
- **The player's own shape (D-058):** a count is its own shape when it is above **`E = max(3, min(hi, maxFit))`**,
  the highest count a bound could have drawn fresh, and it is home's or `cur`'s value. Only then does it keep
  its source's size and unit, as a `steps` above 3 does today. With no bound, `E` = 3: unchanged. A drawn 4
  is therefore never frozen: on the next click it is an ordinary count with its size redrawn.
- **Must change** moves `steps` among the admitted counts inside the bound and up to `E`, never into an own
  shape, as today it never moves into a count above 3.

**The code sites** (`core/src/randomize.cpp`, `kBandSteps[1]` today, so `E` with no bound):

| line | today | with bounds |
|---|---|---|
| :342 | loop over the band 0..3 | loop over `[lo … hi]`, admitting `v ≤ min(hi, maxFit)` (size unlocked) or the locked-size span rule |
| :350 | the span filter applies when `steps ≤ 3` | when `steps ≤ E` |
| :386 | own shape when `steps > 3` | when `steps > E` |
| :409 | `homeOk`: own shape or home's span fits | the same with `E` |
| :727 | must change's set is the counts ≤ 3 | the admitted counts in the bound, ≤ `E` |
| :732 | forced size when the new count's span breaks | unchanged (now reachable up to `E`) |
| :743 | no size or unit move for `cur.steps > 3` | `> E` |

## 5. Interface

`Request` gains `Bounds bounds{}`: per `ParamId`, `{bool set; int64 lo; int64 hi;}`, all unset by default,
in each key's own units (µs, permille, counts), as `getParam` reads them. horde's profile supplies them; Arp
never stores them. Same purity: no allocation, bounded work (a widened band stays within the legal range,
at most 251 values, under `kMaxCands` = 256), no state. SPEC §15.1's input list names `bounds`, so an
implementation from the spec alone still reproduces the digests. The lab's port gains the same argument, and
the dumped known answers (`tests/core/randomize_cases.json`) gain cases with bounds, so the lab smoke checks it.

## 6. Checks, each with a must-fail plant

1. **No bounds, byte-identical:** RZ1's digest unchanged (plant: an unset bound read as the legal range).
2. **A bound equal to the band, byte-identical,** for all nine keys over RZ1's inputs (plant: the bound's
   top read one short).
3. **Inside:** every result is inside the bound, or home, or `cur`'s value where §2 admits it (plant: the
   bound ignored for one key).
4. **Clamp and swap:** reversed and out-of-range bounds draw only legal values (plant: no clamp).
5. **Chaos 0** returns the centre with any bounds (plant: the centre dropped when outside the bound).
6. **Other keys:** a bound on a non-boundable key changes nothing (plant: `rate` reads its bound).
7. **`steps`:** under every bound and lock, no empty pick (`emptyPicks` = 0, RZ3's assertion) and every
   span within the bound (plant: `maxFit` taken as 8, which RZ3's empty pick then catches).
8. **No freeze:** a drawn 4 under a 0–4 bound has its size redrawn on a later click (plant: `E` held at 3).
9. **Must change stays inside** the bound, and reports `nothingToDraw` when nothing inside moves (plant:
   home admitted as a must-change move).
10. **The sweeps** RZ3 (validity, no empty pick), RZ7 (amount nesting) and RZ11 (must change) run over
    random bounds too, and a second pinned digest covers results with bounds (plant: the RZ1-style
    carried-stream plant, re-used).
