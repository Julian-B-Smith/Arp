# Arp against horde's note-processor 1.0 bar

> horde's checklist is `docs/proposals/note-processor-1.0-bar.md` in horde's tree (B539, ADR-269), M3's gate (D-015).
> This page maps each of its rows to Arp's evidence, so the readiness notice (our seq 21) can point here. **Last verified:
> 2026-12-07** on `main` at `d5c759d` (PRs 51 to 54 merged; Linux CI green under ASan, TSan and UBSan; `./verify fast` green). That
> pass re-read the rows for the manifest, plug-in, cost, factory content, sign-off and name against the repo; the check counts in the
> other rows are as of the 2026-10-27 verification (455 checks per int128 path, `./verify full` green). Status per row: **met**,
> **horde's** (horde's work, Arp supplies what it needs), or **open**.

## 1. It is defined

| Row | Status | Evidence |
|---|---|---|
| A scope list, frozen at the feature freeze | met | `README.md` "What it will do (1.0)"; the freeze (D-018) is in `ROADMAP.md`; after 1.0: `docs/deferred/landed.md` and ROADMAP "After 1.0" |
| Declared in a manifest: key, unit, range, default, morph class, rate class; keys frozen | met | `spec/params.json` (RATIFIED, hash-pinned by `spec/MANIFEST`): 50 settings, each with `key`, `label`, `kind` (the morph class), range, default, and unit / display format / enum labels (D-035). Checks: `tools/core_params_check.py` (the C++ defaults and enum lists equal the file; every setting carries what the face needs; each with a plant). Rate class: every setting is a per-block snapshot (SPEC §9); `enabled` acts at offset 0 |

## 2. It plugs in

| Row | Status | Evidence |
|---|---|---|
| The note vocabulary: `NoteRef` identity, never a bare key; base pitch, bend separate | met | SPEC §1.2; `core/include/arp/types.h`. Arp emits base keys only, never a bend. Checks: N1 (one NoteOff per NoteOn, same ref) over id-ful and id-less refs; the id-less re-press checks; LOW-A (no ref reuse after `prepare`) |
| No engine assumed downstream | met | The shipped library is standard-library C++20 only; `tools/core_test.sh` builds and runs the shipped smoke from the 15 files in `docs/horde-copy-in.md` alone, with plants for a missing file and a stale hash |
| Morph and presets: every setting a per-corner target; discrete switches at the threshold; the bank selection too | met (core side) | horde resolves the blend and its per-key pick and latch (SPEC §9, D-055; the checks use a stand-in host rule, since the core only sees values change); the core applies each change where §9 says. Checks: T8/T9 over all 42 discrete settings, 47 morph-driven sessions (N1, G1), the bank- and order-selection morph checks (M3a), a preset load changing 47 of the 50 settings at once (the three randomness amounts excepted: a test gap, after 1.0) at six states. The user pattern rides in the module preset, per corner (horde, D-034 Q-H6) |
| Triggers never create a history node | met (core side) | Triggers are `Trigger{lane, sampleOffset}` events with no state and no terminal (SPEC §8). Check T1 (once per firing step, at its first on). Undo is horde's (D-034 Q-H9) |

## 3. It is correct

| Row | Status | Evidence |
|---|---|---|
| Every emitted note ends exactly once, on every path (incl. preset load) | met | N1 with three plants over every T-row (T1-T21 counted), id-ful and id-less; C1 (event cap keeps the off-reserve); the preset-load sessions (M3a); 30 + 30 seeded random sessions; 2,000 seeded tiny-capacity sessions in the digest |
| Sample-exact timing against the transport, never at block boundaries; time signatures as data | met | G1 (blocks 1/7/64/512/4096), G2, G2b, G5; bar starts at 3/4, 6/8, 7/8, 5/4 and mid-session meter changes at several tempos (M3a) |
| Deterministic: same input, transport and seed give the same output; mulberry32; no wall clock | met | D1 (known answers against the lab and an independent Python implementation; the epoch in every draw); the byte-identical digest (42,226 runs) |
| Sample-rate and block-size independent | met | G1 across block sizes; G4 (ticks identical at 44.1/48/96/192 kHz) over every session family; chord-stage notes checked on their cause's sample |
| Real-time safe: no allocation, locks or system calls | met | A1 (an allocation hook: 0 calls in `process`/`reset`/settings changes over every session); the CI `sanitize` job (ASan, TSan incl. the real-thread user-pattern test, UBSan) on Linux |
| No input, no output (notes) | met | 1,728 sessions with no keys and no latch emit 0 notes (M3a). Trigger lanes may run with no keys under restart bar/free, as SPEC §2.5 rules; horde amends the row to say the row is about notes (D-034 Q-H8) |
| The pedal and restart behave as ruled | met | The held-set checks (pedal holds Arp's input, CC 64 consumed, D-000 Open 3); restart chord/bar/free known answers and RP1 (M2b); horde's own pedal holds `direct` voices only (D-034 Q-H5) |
| Scale quantize keeps every note in the scale | met | Q1-Q5 (an exhaustive nearest-key oracle over every mask, root and key) |

## 4. It is affordable

| Row | Status | Evidence |
|---|---|---|
| A measured CPU cost in Release, inside the ≤ 2 % slice | met (with a published input envelope; the margin is thin) | `docs/horde-copy-in.md` "The quoted input limit" (the idle re-measure of 2026-10-29, D-042): every settings-only load within 2 % after horde's ×4 heuristic (0 of 195 configurations over), the heaviest 1.79 % native / 1.91 % two-word (one CPU-time pass 1.97 %); incoming notes up to 1,000 events/s with every setting, where the tightest case reads about 1.97 %, within the run-to-run spread of the slice. Partly inferred, blocks under 16 not measured, never gated; not min-spec verified |
| A memory figure, worst case, all allocated at prepare | met | `sizeof(arp::Core)` about 95 KiB of fixed tables, plus at most 1.26 MiB at `prepare()`; 1.35 MiB worst case in all; nothing allocated while processing (the bench and A1) |

## 5. It is usable

| Row | Status | Evidence |
|---|---|---|
| A face in GUI 3's design system | horde's | horde builds it (D-034 Q-H9) from `spec/params.json`'s names, units, formats and enum labels (D-035) |
| Undo covers every control edit | horde's | horde's, one step per control gesture; a trigger makes none (D-034 Q-H9) |
| Factory content: an init and the starter bank | met | 13 presets in horde's `horde.module-preset/1` (B550, seq 10 and 14): `presets/factory/*.json`, generated by `tools/gen_presets.py`; the preset gate in `./verify` (canonical form, every key once, legal values, the shipped core loads each with nothing clamped, each rule with a plant; D-063); each preset's sound pinned by a golden (D-068, D-069). Init is every default with the module off. Sizes in the readiness notice |
| A manual page (SHOULD) | met (Arp's side) | `docs/manual/arp.md`, the content of horde's section "The arpeggiator" in horde's manual conventions; its settings table is generated from `spec/params.json` and checked in `./verify fast` with plants; an independent review for accuracy (two rounds, no HIGH). Copied into horde's manual by a filing; five questions stay open there (named own scales, step-field labels, factory presets, the input-rate figure, the editor's place) |

## 6. It is signed off

| Row | Status | Evidence |
|---|---|---|
| An independent critic review of the core and its oracles | met | Opus critic reviews at every milestone, sourced separately from the Sonnet author: M1a, M1b, M2a, M2b and its re-check, M3b and two re-checks, M3c, and every M3 piece since (the blend CPU step, randomize bounds, the flip check, the user-pattern text, the presets and their goldens, the readiness notice); no HIGH open (`docs/spec-review-r*.md` for the spec; the traces for the core) |
| The human's listening sign-off | met (2026-10-27; 2026-11-29 and 2026-12-07) | 18 of 18 scenarios "sounds right" (D-037); then 32 scenarios of the shipped core, the 13 presets included: every "not sure" explained, two presets changed and re-heard as "sounds right" (D-066, D-068; `traces/2026-11-29-listening-signoff.md`) |
| Its name cleared (B433) | **screened, not cleared** | US registers screened 2026-10-29: a plain descriptive label, LOW risk, the human's GO (D-043). EU and WIPO registers and counsel still open, before any commercial release (ROADMAP Phase N). Stated plainly to horde in our seq 21, whose row it is to judge |
