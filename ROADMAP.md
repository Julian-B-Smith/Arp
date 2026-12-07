# ROADMAP — Arp

Single source of truth. Only the lead session (or the human) edits this file.
State lives here; conversations are ephemeral. The *why* behind ratified choices
lives in `DECISIONS.md`; horde's terms are in `intake/` and `SPINUP-BRIEF.md`.

## Status

- **Phase:** **Phase A DONE 2026-10-23**: the spec is RATIFIED (D-022) and protected, and functionality is frozen (D-018).
  M1a (T-003) and M1b (T-004, PR #19) merged; **M2 (T-005) gate met 2026-10-23, merged (PR #20)**, with a repeats follow-up PR; then M3 (ROADMAP §Phases).
- **Oracle:** `./verify fast` = kit integrity, leak gate, private-name gate,
  structure, manifest, intake pin, spec pin, the **lab smoke** (SPEC §11, each
  check proven on a planted fault) and the **C++ core suite** on both int128 paths
  (409 checks each after M2) plus the params and bank drift checks. `full` = `fast` for now.
- **Functionality freeze (the human, 2026-10-22, D-018): IN EFFECT** once the repeats and chord-stage PR merges. 1.0
  scope is frozen; any further feature needs an explicit unfreeze decision. Next: play the lab, ratify the spec, M1.
- **Hard date:** horde's module cutoff **2026-12-11**. The 1.0 arpeggiator
  meets horde's MUST rows by then, or it ships after 1.0. The rows are horde's
  `docs/proposals/note-processor-1.0-bar.md` (answered 2026-10-22, D-015).
- **Last human ratification:** 2026-10-21 — manifest ratified by poll (D-003);
  scope widened by poll twice the same day: the pattern bank (D-004), and
  four Phase 0 additions (D-006).
- **Cutoff risk:** the 1.0 surface has grown three times since ratification
  (D-004, D-006, D-007, D-011), then time mode and the pattern library (D-016),
  which are not yet placed in the yield order (ask at the next gate). If the cutoff tightens, **ratchets yield
  first, then the user pattern, then probability, then triggers**. All are
  pattern data that can ship after 1.0, because `spec/bank/` reserves their
  fields now.

## Phases (each gate is a checkable condition)

### Phase 0 — Prior-art landscape (agent swarm)
Arpeggiator and step-sequencer design: published literature and the public
feature sets of hardware and software arps (mode sets, latch and hold, pedal
handling, restart and retrigger rules, swing, gate, velocity accent); known
failure modes (stuck notes on transport stop, double note-offs, block-boundary
jitter); **pattern banks** (order-style taxonomies and step-pattern banks,
D-004), including any screenshots the human shares as inspiration; and a first
name-collision check. "Arp" is generic and certainly
collides, so the check feeds horde's B433 clearance rather than clearing it.
Clean-room: public documentation and listening only; never borrow another arp's
mode names, presets or UI text.
- **Gate:** `docs/prior-art.md` exists, dated and cited; DECISIONS records what
  it changes (reuse / avoid / differentiate). Name findings go to the human.

### Phase A — Spec + lab twin — DONE 2026-10-23 (D-022)
- `spec/`: the scope list (manifest `scope_1_0`) and the parameter manifest:
  every key, unit, range, default, and its morph behaviour (continuous blends;
  discrete switches at a threshold). Also:
  - **the terminal-path table**: every way an emitted note ends, one row per
    path, each row a test in M1;
  - **the held-set state machine**: keys, latch, the sustain pedal as input
    hold, and how they compose;
  - **the three restart rules** as one parameter (chord-from-silence / bar /
    free-running), each with its invariants;
  - **the morph rule for discrete settings**: where the threshold sits, when a
    switch lands relative to the grid, and that no switch strands a note
    without its terminal;
  - **the pattern bank format** (D-004): order styles as generic algorithms and
    step patterns as data (rest/tie, accent, gate, octave jump per step); how a
    step pattern combines with an order style; the starter bank's entries (Q-A3);
  - **latch's two behaviours** (replace / append) in the held-set state machine;
  - **gate above 100 %** and the same-key overlap rule (off-then-on at one
    sample, forced terminal at the next step);
  - **the tick grid** (15,360 per quarter, the half-open block window, the
    block-start conversion rule, ratchet sub-steps, swing parity from the
    absolute step);
  - the random draw (seed, absolute step, lane), used by random modes and
    per-step probability;
  - the random mode's seed and stream rules;
  - the quantize rule (nearest in-scale pitch, and the tie-break);
  - the transport rules (stop, jump, loop, tempo change).
- `lab/`: a single-file browser listening twin (not a parity target), seeded
  and wall-clock-free, with an on-screen keyboard or MIDI in. It runs headless
  under a Node smoke in `tools/`.
- **Gate:** the human ratifies `spec/` (it is then protected); `./verify fast`
  runs the lab smoke (seeded → identical event stream; every note on has
  exactly one terminal over a scripted session; output identical across block
  sizes), each detector with a planted control.

### M1a — C++ core: the skeleton and the seam — gate met 2026-10-23 (T-003)
The C++20 core proves the hard parts first, on the smallest feature set. It is
the RATIFIED `spec/SPEC.md` made real, judged by its invariants; the lab is
not a parity target.
- **`core/`:** a CMake library, self-contained and framework-free, buildable
  without horde (horde copies it in at our V1, D-015). C++20, standard
  library only, no allocation after `prepare`. The NoteRef-compatible
  identity type is a local placeholder behind the FOUNDATIONS surface until
  that brief resolves (survey Q6).
- **Scope:**
  - the public API (`prepare` / `process` / `reset`, a settings struct
    mirroring `spec/params.json`, events with output refs and stream tags);
  - exact 128-bit positions, with a **portable** int128 (a fast path where
    the compiler has `__int128`, and a two-word fallback, because horde may
    build with MSVC);
  - the three-band host clock (§2.2), the free clock (§2.4), the once-guard
    and pending queue (§4.1, §5.1);
  - the single release path, event caps and the off-reserve (§1.3, §7);
  - the held set: latch replace/append, the pedal, gesture start (§3);
  - order `up` with the plain one-step pattern;
  - gate up to 200 %, T2 within a stream, and the §7 rows that apply.
- **Tests:** a C++ test runner. Plants come from a **test-only** compile flag
  (`ARP_PLANTS`), so the shipped library contains none.
  - The checks: N1 over the applicable T-rows, G1 (block sizes 1…4096), G2,
    G4 (44.1/48/96/192 kHz), G5 (re-base jitter), D1, and A1 (no
    allocation in `process`, `reset` or settings changes).
  - The int128 fallback passes the same tests.
- **Gate:**
  - `./verify fast` builds and runs the suite (CI too), green;
  - every planted control is proven to fire, recorded in a trace;
  - an independent critic review has no open HIGH findings.

### M1b — C++ core: every order style, pattern field and clock (T-004) — gate met 2026-10-23
- **First, the M1a critic's two LOWs** (re-check, 2026-10-23):
  - **LOW-A:** after a `prepare()` that leaves owed offs, start the output id counter above the largest owed id,
    so an owed off and a new note never share a ref (`intake/note-vocabulary.md` §1).
  - **LOW-B:** widen the fast-math guard to `__FINITE_MATH_ONLY__`, or test exponent bits, so `-ffinite-math-only`
    can't optimize away the finiteness checks.
- **Scope:**
  - all 16 order styles (§4.2), including the chord + note styles and
    `shuffle` without back-to-back repeats;
  - every step-pattern field (§4.3): tie look-ahead, ratchets, probability,
    triggers, picks, and `step` × the pattern step size;
  - transposition steps and step offsets in **semitones** (§4.7, §4.3). The **degree** unit needs the effective
    scale and the quantize stage, so it moves to M2 (approved by the human, D-025);
  - the user pattern (§4.6), triple-buffered, storage from construction;
  - time mode (§2.6), with the smooth step-time sweep.
- **Gate:** R1, U1, X1 and ST1 (their semitone parts), TM1–TM3, K1, T1, P1, N2, S1 and the order-style tables,
  each with its plant; the M1a suite still green; a critic review with no open HIGH.

### M2 — C++ core: scale, feel, restart, morph, chord stage (T-005) — gate met 2026-10-23
- **Scope:**
  - quantize: global or own scale, `scale` or `chord_root`, the `lastQ`
    tie chain and its resets (§6);
  - the **degree** unit for transposition and step offsets, and the full six-stage offset order (§4.7);
  - swing and velocity;
  - restart and repeats (§4.5, §4.8);
  - the morph timing of discrete and continuous settings (§9);
  - the chord stage with its own stream and sounding table (§14).
- **Gate:** Q1–Q5, G3, RP1, CH1, X1 and ST1 (their degree parts) and the remaining §11 rows, each with its
  plant; every M1 check still green; a critic review with no open HIGH.

### Cross-check (Layer-E, measured, never a gate) (T-006)
`./verify full` runs a shared set of scripted sessions through the lab's JS
core and the C++ core and reports any difference in the event streams. It
is measured, never gating: the lab is a listening twin, not a parity target.
A difference is investigated against the spec, which wins.

### M3 — horde admission ← current
- The horde-facing surface: parameter table, presets, undo of every control,
  morph targets; horde's copy-in of the core at our V1, with a file list (D-015); the FOUNDATIONS
  note-vocabulary brief when the C++ first touches NoteRef/HeldStack; the
  rows of horde's note-processor 1.0 bar (D-015); CPU in Release, reported (never a CI gate), and
  evidenced against horde's ≤ 2 % budget.
- Goldens cut per pattern/preset (a human gate), then protected.
- **Gate:**
  - every MUST row of horde's `docs/proposals/note-processor-1.0-bar.md` is evidenced, CPU ≤ 2 % of a min-spec
    core included (D-015);
  - a file list for horde's copy-in is shipped;
  - an independent critic review (sourced separately from the author) has no
    open HIGH findings;
  - the human's playing sign-off is recorded here;
  - the readiness notice is filed in our `integrations/hypersaw/` (the provider's mailbox, INTEGRATIONS rule zero; seq 21, 2026-12-07).

  **Due 2026-12-11.**

### Phase N (pre-ship) — Prior-art & IP re-scan + name clearance
- Re-run the swarm; a patent/IP landscape pass; horde's B433 knockout screen
  for the user-visible name.
- **Gate:** dated re-scan appended to `docs/prior-art.md`; conflicts surfaced to
  the human with a go/no-go; name cleared before any public release.
- **Screened so far:** the name, 2026-10-29 (D-043). The label is plain
  descriptive, LOW, US registers only. That is not clearance. The human's
  go/no-go: **GO** on the label (2026-10-29), with the EU, WIPO and counsel
  before any commercial release.
- **Still open:** the swarm re-scan, the patent/IP pass, and the EU and WIPO
  registers.
  **When (D-047):** after the readiness notice, before any public release.

### After 1.0 — Step sequencing and generators
Scoped at the post-1.0 gate with the human: where the step sequencer begins
(Q-P1), the free rate in Hz, horde's FX-device use on MIDI-sidechain notes
(ADR-254), and the generators (`seqgen`).
- **Post-chords** (the human's idea, D-037): chords layered on TOP of each arp note (not before the arp, like the chord
  stage), quantizable to the scale or not, with chance sliders for the chord and for each interval. Open design
  questions: their own stream or `arp`; how they interact with ratchets, ties and gate; draw lanes for the chances.
- **`landed`** — replay the order AND timing of the presses (D-012, deferred by D-014); the full
  design and its lab lessons are in `docs/deferred/landed.md`.

## Queue

### T-001 — Phase 0 prior-art swarm
- **Status:** done 2026-10-21 (`docs/prior-art.md`; D-005, D-006)
- **Scope:** `docs/prior-art.md`, DECISIONS
- **Acceptance criteria:** the Phase 0 gate above.
- **Out of scope:** any spec or code.

### T-002 — Spin-up filings
- **Status:** filed 2026-10-21 (horde PR #1179, autonomous PR #60), awaiting
  their residents' merges; then the balls are theirs (respond-by 11-13 / 11-04)
- **Scope:** horde's `integrations/arp/notice-spinup.md` (carries Q-H1, Q-H2);
  autonomous's `integrations/arp/brief.md` (ecosystem-track registration).
- **Acceptance criteria:** each is filed by a PR in the provider's repo,
  touching only that path, with the human's go-ahead; the outbound table in
  `integrations/README.md` is updated.
- **Out of scope:** the FOUNDATIONS brief (M3, when the C++ first touches
  NoteRef).

### T-003 — M1a: the C++ skeleton and the seam
- **Status:** gate met 2026-10-23: the suite is in `./verify fast`, every plant fires, and the critic re-check found **no open HIGH**. In the M1a PR; CI is the first g++ build.
- **Scope:** `core/`, `tests/core/` (the C++ test runner), the `./verify` wiring (approved by poll, 2026-10-23).
- **Acceptance criteria:** the M1a gate above.
- **Out of scope:** everything listed for M1b and M2.

### T-004 — M1b: every order style, pattern field and clock
- **Status:** gate met 2026-10-23: 189 checks per int128 path in `./verify fast`, every plant fires, and the independent critic review found **no HIGH**; its MEDs settled by the human (D-025: errata E4, E5, the degree unit to M2) and its LOWs fixed. Trace: `traces/2026-10-23-m1b-styles-patterns.md`. Merged 2026-10-23 (PR #19).
- **Scope:** `core/`, `tests/core/`, the trace.
- **Acceptance criteria:** the M1b gate above.
- **Out of scope:** everything listed for M2.

### T-005 — M2: scale, feel, restart, morph, chord stage
- **Status:** in progress (2026-10-23), on `m2/core-scale-feel`, branched from M1b's branch while PR #19 awaits merge.
  #19 merged 2026-10-23, so the M2 PR opens straight against `main`.
  M2a committed (6819232); its critic review found no HIGH (D-026: E6 swing latched per pair, E7).
  M2b committed (b4fc852); its critic review found no HIGH (D-027: E8, E9, E10); the follow-ups are fixed.
  **Gate met 2026-10-23:** 398 checks per int128 path, every plant fires, no open HIGH. Merged (PR #20).
  A focused re-check of the follow-ups (no HIGH) led to D-028 (E11, E12) and the lab CORE catching up on four
  fixes; on `m2/repeats-followup`: 409 checks per int128 path, the lab smoke 151.
- **Dispatches (one implementer at a time, same files):**
  - **M2a:** quantize (§6: Q1–Q5), the degree unit (X1 and ST1, degree parts; the six-stage offset order, §4.7),
    swing (G3; TM1's swing term), velocity modes and accents.
  - **M2b:** restart and repeats (§4.5, §4.8: RP1), the morph timing of discrete and continuous settings (§9:
    N1 over morph-driven switches, plus known answers), the chord stage (§14: CH1).
- **Scope:** `core/`, `tests/core/`, the traces.
- **Acceptance criteria:** the M2 gate above.
- **Out of scope:** the cross-check (T-006), horde admission (M3), anything past the functionality freeze.

### T-007 — M3: horde admission
- **Status:** in progress (2026-10-24), on `m3/admission`. Due **2026-12-11**.
- **The checklist** is horde's `docs/proposals/note-processor-1.0-bar.md` (D-015); the evidence matrix row by row
  lives in `docs/horde-1.0-bar.md` (written as each row is evidenced). CPU follows horde's own convention: Release
  on this machine, × 4 derate as the min-spec heuristic, reported and never gated (horde's two-osc measurement).
- **M3a merged (PR #22):** the bar checks, the copy-in list, the bench, sanitizers in CI (ASan, TSan, UBSan all green).
- **M3b (D-030):** the hot paths optimised; the true worst case (112 chord notes, ratchet 4, 1/64 @999) went from
  45-52 % to 1.2-1.5 % after x4, output byte-identical to the M3a core (digests regenerated independently by the
  lead from 0ef0903 and matched). M3a's bench figure was wrong (its user patterns were never installed): corrected
  in D-030 and the M3a trace.
- **M3b rework (D-031):** the critic found heavier loads (32 keys over 16 channels, every note evicting; the same
  on one channel, every note retriggering). Optimised again: every one of 33 scenarios x 4 rates x 4 block sizes is
  within 2 % after x4 (heaviest of the bench's scenarios 1.3-1.4 %; of any settings-only load the critic could build, 1.84 %); output byte-identical to the M3a core over 42,210 suite runs (incl. 2,000
  seeded random sessions) and 660 bench configurations, digests reproduced by the lead from 0ef0903. The digest's
  run set was compiler-dependent (argument evaluation order in the tests); fixed, Linux CI green; merged 2026-10-25 (PR #23).
- **M3c (D-032):** dense host input (a 32-note chord re-struck every 1/64 at 999 bpm, 2.1-2.3 % after x4) — a per-key
  ref count and an incremental chord-stage update, byte-identical; then the input rate within 2 % is published.
  **Done 2026-10-25:** a re-struck 32-key chord on the heaviest load 2.40 → 1.95 % after x4; refused-press floods
  20 → 2 %; envelope published in `docs/horde-copy-in.md` (edge 3,600 incoming note events/s on the heaviest load,
  9,000 on load A; the notice quotes 1,300 with 10 % headroom, D-033); digests reproduced by the lead from 0ef0903;
  455 checks per int128 path.
- **M3a (as planned):** a Release CPU and memory benchmark (reported); checks for the rows not yet covered —
  several meters and tempos, no input no output, a preset load as a terminal path, the pattern-bank selection as a
  morph target; the copy-in file list with a build-from-the-list check.
- **With horde (filings):** our answer to their chord-stream question (the played note is in `chord`, §14); Q-H6
  (the user pattern in a module preset, per their ADR-169: embedded by value); whether the bar's "no input, no
  output" covers triggers that §2.5 fires with no keys under restart bar/free; who owns the face and undo; the
  factory-content format.
- **With the human:** ~~the listening sign-off~~ **given 2026-10-27 (D-037)**, 18 of 18 on the shipped core (the
  randomness sliders get their own listen); goldens cut per pattern; name clearance (Phase N, B433): **screened 2026-10-29, US only, clearance still open** (D-043: a plain descriptive "Arp" / "Arpeggiator", LOW; the EU, WIPO and counsel are open).
- **Scope:** `core/`, `tests/core/`, `tools/`, `docs/`, the traces. **Out of scope:** any 1.0 feature (frozen).
- **Freeze exception (D-036, 2026-10-27):** velocity and gate randomness with a shared curve, on `m3/randomness`;
  defaults 0 keep the output byte-identical. The listening renders include them before the sign-off.
  Every load still fits 2 % x4 (worst 1.91 %, the 112-note chord, two-word path; estimates from a busy machine). ~~**Before the
  readiness notice: re-measure on a quiet machine and quote one input figure covering every setting (D-038).**~~ **DONE
  2026-10-29 (D-042):** measured idle, settings alone fit on both paths (worst 1.91 % two-word); the quoted input limit is
  **1,000 events/s with every setting**, the thin margin stated plainly (about 1.97 % x4 at the tightest case, two-word 192 kHz; D-033's 10 % CPU margin dropped). `docs/horde-copy-in.md`.
  Listening piece 17.
- **G4 at the clock hand-over: RESOLVED 2026-10-27 (D-039).** The edge fuzz's session 20 was the test host's (it replayed
  stops at rounded samples); the host is fixed and G4 is strict over the fuzz. The critic then found input-vs-step order inside
  one sample was unspecified (E13): input first is kept (option C), and G4 covers causes more than two samples apart.
- **The manual page (horde's bar §5, SHOULD; started 2026-10-28).** Arp writes the content of horde's manual section
  "The arpeggiator" (horde `docs/manual/17-midi-and-mpe.md`, PENDING there); horde copies it in later through a filing.
  Acceptance criteria:
  1. `docs/manual/arp.md`, in horde's manual conventions (horde `docs/manual/README.md`): written for musicians, never asks
     the reader to open the spec; settings in **bold** by their display names (`spec/params.json` `label`), the panel path
     marked *(page pending)* until GUI 3 exists; horde's units and status lines; figure and audio placeholders in horde's
     `[[FIG:…]]` / `[[TAB:…]]` / `[[AUD:…]]` form, listed in `docs/manual/figures.json`.
  2. Every behaviour it states is ruled in `spec/` (cite the section in a comment, not in the prose); nothing invented.
     horde's own behaviour may rest on horde's recorded answers (D-015, D-034; lead's ruling 2026-10-28, after the critic
     asked); a part horde has not built yet (the stream-scoped pedal, their RC-6.7) carries a PENDING status.
  3. The settings reference table is GENERATED from `spec/params.json` (name, range, default, unit or choices), with a
     check that the page's table equals the generator's output and a plant that makes the check red.
  4. An independent Opus critic review for accuracy against the spec, no HIGH open.
  The check runs in `./verify fast` (`manual_gate`), approved by the human by poll 2026-10-28.
- **Acceptance criteria:** the M3 gate above.
- **Rulings of 2026-10-29 (D-044 to D-047), the work they open:**
  - **Arp's own randomize** for horde's Random page (D-044, a freeze exception). Settings only, with two verbs,
    structure and values. It is seeded, honours chaos and locks, and runs off the audio thread. **Acceptance criteria
    (proposed; the design comes first):**
    1. a design doc of each key's class, the never-draw set, the safe ranges and the API, reviewed by a critic with
       no HIGH open;
    2. the implementation in `core/` with invariant tests and plants: deterministic for a seed; every result passes
       the settings validator; locks and never-draw keys are untouched; chaos 0 changes nothing;
    3. the reply to horde's brief (seq 10), with the scale-names question and the seq-12 reminder (D-047).
  - **"Ableton" out of forward-facing text** (D-045): the spec §4.7 heading and header note, the `params.json`
    note, the README, the lab, the manifest; spec re-pinned; no behaviour change.
  - **Bank-pattern goldens** cut and protected (D-046); the preset goldens follow the presets.
  - **The manual:** fill in the input-rate OPEN note with D-042's 1,000.
- **Stochastic pattern blending under morph (D-050, 2026-10-30, a freeze exception for 1.0).** Each step plays one
  morph corner's step pattern, drawn with chance = that corner's weight; horde's four corners drive it; step patterns
  only. **Acceptance criteria (proposed; the design comes first):**
  1. the lab: a "stochastic blend" morph rule on the A/B card, its provisional rules labelled, heard by the human;
  2. a design note (`docs/design/morph-blend.md`) whose open questions (ties across corners, patterns of different
     lengths, which settings travel with a pattern, the user pattern, the draw lane, the interface) are answered by
     the human, reviewed by a critic with no HIGH open;
  3. a SPEC amendment ratified by the human and re-pinned; the core with invariant tests and must-fail plants (one
     terminal per note, block-size and sample-rate independence, determinism); weights at a single corner give
     output byte-identical to today's;
  4. the brief to horde for the interface change, shown to the human before it is filed.
  **Heard and kept 2026-11-02 (D-051).** Design draft: `docs/design/morph-blend.md`; its finding is that horde's
  per-parameter morph menu can be the switch, so `spec/params.json` need not change. Unconfirmed by horde.
  **Superseded 2026-11-02 (D-053, D-054):** the arp follows `morph.law`, one rule per law, with flattened patterns stored as
  compact layers so that every morph position stays saveable. Revision 3 reviewed by a critic, its findings applied.
  **Brief filed 2026-11-02 (seq 15, horde PR #1343, respond-by 2026-11-13), ahead of the spec amendment.** Criterion 3 (spec,
  core, gates) waits on horde's answers. **Fallback:** Arp ships the one-value behaviour, and the blend follows after 1.0.
  Criterion 1's prototype still uses a two-corner, position-free draw and differs from the design; the core is the target.
- **horde's seq 16 (D-055, 2026-11-03): yes, with a check before it ships.** Ships in 1.0 only if our A/B fits 2 % and horde's CPU
  pass and morph are done (no date from horde); the human's go or no-go. **Order, the human's:** the blend's CPU first, behind a
  build flag; then presets and bounds. Owed to horde: the A/B, the memory figure, the design as it lands. Budget figures: in our seq 17.
  **Closed for 1.0 (D-060, D-061, 2026-11-29): the blend follows 1.0, its switch off.** Criteria 1-4 met. 5 met for the A/B; its idle
  absolute half is owed. **6 is not met and is deferred:** the x4 estimate straddles 2 % and the peak is unmeasured
  (`traces/2026-11-29-blend-verdict.md`). Both are owed before the switch goes on in a release: the idle run on both paths for B++ and
  the 112-key chord, plus a tie-heavy variant on the 112-key load. Capture, `/2`, the SPEC amendment and the lab follow 1.0.
  **7 stays in 1.0, after the bounds** (D-061: SPEC §9's flip groups ship without the blend). **Order now:** bounds (started), criterion 7's session, presets,
  then the readiness notice. horde's seq 18 (4,096 B per corner) answered in our seq 19 with today's `/1` figure.
  **Acceptance for the staggered-flip session (criterion 7, D-061; flag off, 1.0 behaviour):**
  1. a session in the core suite built from two to four full settings "corners" that differ in every §9 group, where each of the
     four groups (scale; transposition; the chord stage with `arp_enabled`; rate) flips as a whole to another corner's values, each
     group at its own staggered sample positions, several times, never aligned with each other or with block boundaries, and
     `pattern` plus at least one other ungrouped discrete key flipping on their own; held chords, re-strikes, latch and the pedal
     in play, so notes are sounding across every kind of flip, `arp_enabled` off and back on included;
  2. N1 holds over it (one terminal per note, with host ids and with id-less refs); G1 holds over it (absolute samples identical at
     block sizes 4096/512/64/7/1, each flip delivered at the same absolute sample at every block size);
  3. coverage counters printed and checked above zero: flips per group, notes sounding at a flip, notes ended by a flip;
  4. **(amended, D-062)** a check of what each flip may do to sounding notes (no chord-stream note cut and re-struck at a flip; an
     arp-stream note ended at a flip only if it was due, or at `arp_enabled` off or a sync/time switch), and the core's existing
     flip-path plants (`arpToggleEndsChord`, `chordRestartAll`, `morphSwitchCuts` at least) failing the session through it, plus the
     existing N1 and G1 plants firing on it. (Was: a new plant only this session catches. A critic showed none exists: the harness
     cuts a block at every flip, so N1 and G1 cannot see flip timing or values.)
  5. the core's output unchanged: the flag-off digests and goldens do not move, and no core change bar a plant hook.
  **Built 2026-11-29** (`2c6db5c`, then `04be299` and `0d44a61` on two critic rounds, ACCEPT WITH FIXES, no HIGH; D-062): F1 with
  the flip check (A1, A2, C1-C4), each rule and the block-start check with a must-fail control; four core flip-path plants fail F1
  through it; the other four are caught by `test_m1b.cpp` / `test_m2b.cpp`. Traces: `traces/2026-11-29-flip-groups-*.md`.
  **Acceptance for the CPU step:**
  1. the core's blend behind a compile-time flag that defaults off, holding every part that costs real-time CPU or memory: the set input,
     the operator, the race, look-ahead over the draw, the hold, repeats and the corner slots. Capture and the `/2` text are off the
     audio thread and may follow;
  2. flag off: the digests and goldens byte-identical; the copy-in hashes updated for the new source;
  3. a flag-on build and suite in `./verify` (approved, D-056), with must-fail plants for what it covers;
  4. a bench family: the worst load in `docs/horde-copy-in.md` with 4 and 16 busy layers, over the existing rates and block sizes, plus a
     tie-heavy case for the look-ahead's peak;
  5. the method of D-041 and L0004: the alternated A/B's ratio, plus absolute figures from an idle machine, on both int128 paths;
  6. **the verdict:** absolute x4 at or under 2 %, reported with the peak, and the memory above 95 KiB, to the human and horde;
  7. one N1/G1 session with staggered per-group flips, so the rule SPEC §9 now states is exercised.
- **The user pattern's text in the core (D-065, 2026-11-29; 1.0).** horde stores a player's own pattern as `arp-user-pattern/1` text
  inside Arp's module preset and never parses it; the core had no reader or writer. **Acceptance:**
  1. a reader (text -> `UserPattern`, or a refusal with its reason) and a writer (`UserPattern` -> text) in the core, public, off the
     audio thread, standard library only, following SPEC §4.6's format rules exactly (unknown fields ignored, any other `format`
     refused, padded or truncated to `length` clamped 1-16, every field validated by `setUserPattern`'s rules, the `pick` encoding);
  2. the writer's canonical form equals the lab's export for the same pattern, so a file saved by either loads in both;
  3. known answers: every file in `lab/patterns/` read identically by the C++ reader and the lab's; write, read, write byte-identical;
     malformed text (truncated or invalid JSON, over the size or depth caps, invalid UTF-8) refused with a reason, and well-formed
     hostile text (wrong types, huge numbers, long strings) read by SPEC §4.6's default-or-clamp rule, never a crash; each rule with a
     must-fail plant (wording amended by D-067);
  4. the new files in the copy-in list and its hashes; flag-off digests and goldens unchanged.

- **horde's seq 14 (D-051, 2026-11-02), the work it opens, in this order:**
  1. **The blend's design** (above) settled, so we know whether a new setting would force the presets to be redone.
     Done: horde keeps `discrete`, so the presets wait on nothing but this order (D-055).
  2. **Optional per-key randomize bounds** (approved; alongside): numeric keys, clamped to the legal range, byte-identical
     with none given; SPEC §15 amended and re-pinned, with a plant.
     **Built 2026-11-29** (`f58d8c5`, the critic's fixes `5810212`): RZ17-RZ27 with plants, SPEC §15.10, the lab port; reviewed by an
     Opus critic (ACCEPT WITH FIXES, fixes applied). Our notice to horde: seq 20, `integrations/hypersaw/notice-randomize-bounds.md`.
  3. **Init and starter presets (B550):** enums by name in a `names` map, `basis` 0, drafted by the lead, judged by the
     human by ear; then the preset goldens; then the readiness notice.
     **Acceptance (D-063, 2026-11-29):** (1) the 13 presets of `docs/design/factory-presets.md` as files in horde's
     `horde.module-preset/1` format, generated deterministically from one source by a tool; (2) a preset gate in `./verify`:
     every file well-formed, `module_version` = sha256 of `spec/params.json`, every key present once (7 in `values` with `basis` 0,
     11 enums in `names` by valid name, the rest in `absolute`), every value legal, `origin_id` unique, each file byte-identical to
     its canonical re-serialisation (save, load, save), and the shipped core loading each one through its own parameter API with
     nothing clamped or refused; each rule with a must-fail plant; (3) each preset rendered by the shipped core over the shared
     phrase onto the listening page; (4) the human's keep/change/drop by ear; (5) then the preset goldens cut (`tools/core_golden.sh`,
     a recorded decision) and the sizes sent to horde (seq 18 item 3).
     **(1)-(4) built; the re-listen passed 2026-12-07 (D-068). (5) built 2026-12-07: 13 preset goldens cut from 86fd663, critic ACCEPT WITH FIXES, all fixed (D-069). The sizes to horde ride the readiness notice.** **Acceptance for (5), the preset goldens (D-068):**
     a. `tests/core/goldens/presets/<stem>.txt`, one per file of `presets/factory/`, what the SHIPPED core (no ARP_PLANTS) plays for the
        preset loaded through `tests/core/preset_load.h` from `tools/gen_presets.py --flat`, over the shared phrase exactly as
        `arp_render` plays it (one definition of the phrase, used by both), at the bank goldens' sample rates and block sizes; the
        format of the bank goldens (header, run lines of hashes, an event excerpt), the two block sizes of one rate reading the same
        (D-069: the goldens end at exactly beat 19, the render pads to its last block, so the render's tail after the phrase differs);
     b. `tools/core_golden.sh cut` writes them too, each header recording the cut commit and the sha256 of the preset input;
     c. `tools/core_test.sh` checks them on both int128 paths: the committed set exactly the factory stems, every file reproduced;
     d. a must-fail plant per preset: perturbing one preset's output turns the check red under that preset's name and no other;
     e. the bank goldens, the stream digests and the listening renders byte-identical; `./verify fast` green.

- **After 1.0 (test gap, the notice's critic, 2026-12-07):** the preset-load session (`tests/core/test_m3.cpp`) changes 47 of the 50
  settings; add `vel_random`, `gate_random` and `random_curve`, so a preset load is shown to end every note with them too.

- **After 1.0 (D-066):** an option for whether re-pressing a latched note releases it (today always on); a new setting, so a
  `spec/params.json` change, a new `module_version` and a preset migration.

## Open questions (blocking — ask the human or horde)

- **Q-H1 — which MUST rows bind Arp: ANSWERED by horde (D-015).** horde's `docs/proposals/note-processor-1.0-bar.md` (incl. CPU ≤ 2 % of a min-spec core); it is M3's checklist.
- **Q-H2 — how horde consumes the core: ANSWERED by horde (D-015).** copied into horde's tree at our V1 by a horde PR recording our commit; keep the core self-contained, ship a file list.
- **Q-H3 — the trigger-lane handoff: ANSWERED by horde (D-015).** `Trigger{lane 1–8, sampleOffset}` as proposed; horde shows "Arp · T1–T8" event sources.
- **Q-H6: ANSWERED (horde seq 8, D-034):** embedded by value in Arp's module preset (`arp-user-pattern/1`), per corner.
- **Q-H8: ANSWERED (D-034):** the row is about notes; triggers may fire with no keys under bar/free. horde amends it.
- **Q-H9: ANSWERED (D-034):** the face and undo are horde's; they need display names and formats in `spec/params.json`.
- **Q-H10: ANSWERED (D-034):** Arp authors the factory presets as horde preset files, **once horde sends the format
  (their B550)**. Blocks the M3 factory-content row only.
- **Q-H7 — A third stream, `chord`: ANSWERED by horde (seq 6, their ADR-272):** three toggles per source;
  their question back (is the played note `chord`?) answered (b) in our seq 7 (D-029).
- **Q-H5 — Stream-scoped pedal: ANSWERED (D-034):** horde's pedal holds `direct` voices only, once the stream
  behaviour is built (their RC-6.7).
- **Q-A5 — Whether pre-roll plays: SETTLED 2026-10-23 by poll (D-021).**
- **Q-A1 — The morph threshold rule for discrete settings: SETTLED 2026-10-23 by poll (D-021); AMENDED 2026-11-03 (D-055, D-056).**
- **Q-A2 — Restart × morph: SETTLED 2026-10-23 by poll (D-021).**
- **Q-A3 — The starter bank's entries: SETTLED 2026-10-23 by poll (D-021).**
- **Q-A4 — Phase 0 extras:** CLOSED 2026-10-21 by poll (D-006). All four
  are in 1.0.
- **Q-P1 — Where the step sequencer begins** (an extension of the arp's grid,
  or its own lab/module here). Decided at the post-1.0 gate (survey Open 6).

## Deferred / demoted

- **Bank growth beyond the starter set:** after 1.0, as data on the bank
  format (D-004 supersedes the survey's "extra modes after 1.0").
- **Standalone plugin:** no (survey Q1); any change is a later, logged decision.

## Graduation criteria

Arp graduates from interactive design to autonomous queue work when the
remaining open questions are infrastructure, not playing. Still in the
judgment column: Q-A1, Q-A2, Q-A3 (the starter bank), the lab's feel.
