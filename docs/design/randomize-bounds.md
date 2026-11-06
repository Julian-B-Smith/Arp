# Optional per-key randomize bounds — design, revision 1

> **Origin.** Arp lead session, 2026-11-05, for ROADMAP T-007 ("horde's seq 14", step 2) and D-057.
> horde asked for them in seq 14 (`integrations/hypersaw/response-preset-format-and-randomize.md`,
> Q2: "please add the optional per-key bounds, clamped to the legal range"; their ADR-318 ruling 2
> has a randomization profile hold "each parameter's home and bounds").
>
> **Status: DRAFT.** The human's five answers are in D-057. Not yet reviewed by a critic; SPEC §15 is
> not yet amended (`spec/` is pinned: the amendment and its re-pin are the human's gate).

## 1. What it is

A randomization profile can give any of nine numeric settings its own range. That range stands in
for Arp's built-in band (`spec/randomize.json` `keys[].band`) for that click. With no bound given,
`randomize` is byte-identical to today's, for every input (RZ1's digest is unchanged).

## 2. The rules (D-057)

- **Which keys:** the nine with a band, the ranged numbers: `step_time_us`, `steps`, `gate`, `swing`,
  `vel_fixed`, `vel_random`, `gate_random`, `random_curve`, `repeats`. A bound on any other key is
  ignored (a check proves it changes nothing).
- **Replace, capped by the legal range:** a bound replaces the key's band, clamped into
  `spec/params.json`'s legal range, so a profile may widen as well as narrow (gate 100–200 is legal
  though the band stops at 100). If `lo > hi` after clamping, the two are swapped (the lead's default,
  stated to the human; a profile that swaps its ends still means one range).
- **Home is still allowed:** the bell's centre stays a candidate even outside the bound, exactly as
  §15.5 adds it outside the band today (`bellRange` adds the centre as one extra candidate, not by
  stretching the range: `core/src/randomize.cpp:178`). So chaos 0 and the keep test return home, and
  §15.9 (chaos 0 with `home = cur` returns `cur`) holds with any bounds. A bound limits where a
  **new** draw lands.
- **Same bell width:** `s8` is still computed over the full ladder's length `n` (§15.5), so chaos feels
  the same with or without a bound; the bound only removes candidates.

## 3. Per key

| key | built-in band | a bound's legal cap | notes |
|---|---|---|---|
| `gate` | 25–100 | 1–200 | `bellRange` with the bound for the band |
| `swing` | 500–667 | 500–750 | the same |
| `vel_fixed` | 64–120 | 1–127 | the same |
| `vel_random`, `gate_random`, `random_curve` | 0–40, 0–40, 0–100 | 0–100 | the same |
| `step_time_us` | 40,000–1,000,000 µs | 10,000–2,000,000 µs | ladder rungs inside the bound; home off the ladder keeps §15.5's nearest-rung rule |
| `repeats` | 1–8 | **1**–16 | a bound's floor is 1, not the legal 0: 0 means "never stops", a liveness change, not a count. Today's admitted set (§15.7) with the bound's top for 8: `cur`, every count above it up to the top, and home if home is 0 or above `cur`. Must change moves within it. |
| `steps` | 0–3 | 0–8 | see §4 |

## 4. `steps` above 3 (D-057, answer 5)

Today a `steps` above 3 is reached only as home's or `cur`'s own value, and it keeps that source's size
and unit: the player's own shape (§15.6, step 2). With a bound reaching above 3:
- a **newly drawn** 4–8 is treated like 1–3: its unit by step 2, its size drawn from the unit's table
  with only intervals within the span bound (24 semitones or 14 degrees), forced if home's size breaks it;
- **home's or `cur`'s own value above 3** keeps its shape, exactly as today;
- with `step_size` locked, step 1 admits only counts whose span with `cur.step_size` is within the bound,
  plus `cur.steps`, as today;
- must change moves `steps` among admitted counts within the bound (today: within 0–3).
Where today's code tests "above 3" (`kBandSteps[1]`, `core/src/randomize.cpp:342-409, 724-743`), the
test becomes "above 3 **and** equal to home's or `cur`'s value".

**Open for the critic:** at 8 steps the span bound admits only sizes up to 3 semitones (or 1 degree),
so a wide `steps` bound plays narrow passes. That is the existing span rule doing its job, not a new one.

## 5. Interface

`Request` gains `Bounds bounds{}`: per `ParamId`, `{bool set; int64 lo; int64 hi;}`, all unset by
default. Values in each key's own units (µs, permille, counts), as `getParam` reads them. horde's profile
supplies them; Arp never stores them. Same purity: no allocation, bounded work, no state.

## 6. Checks (each with a must-fail plant)

1. No bounds: RZ1's digest unchanged (plant: apply a default bound equal to the band, but off by one).
2. Every result inside the bound, or equal to the centre (plant: ignore the bound for one key).
3. Clamp and swap: a bound beyond the legal range or reversed draws only legal values (plant: no clamp).
4. Chaos 0 returns the centre with any bounds (plant: the centre dropped when outside the bound).
5. A bound on a non-boundable key changes nothing.
6. `steps` 4–8 drawn under a wide bound keep every pass within the span bound (plant: the own-shape
   test left as "above 3" only).
7. `repeats` never draws 0 under a bound with `lo = 0` (plant: the floor at the legal 0).
8. The bell is unchanged inside the bound: weights equal today's for every candidate both have.
