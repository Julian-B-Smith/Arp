# Arp — DECISIONS (append-only)

> The decision log. Append only: never edit or delete a prior decision;
> supersede it with a new one that cites it. ROADMAP.md holds task state,
> acceptance criteria and open questions; the *why* behind a ratified choice
> lives here. Status words: PROPOSED (lead's answer, awaiting the human) ·
> RATIFIED (human said yes, date) · SUPERSEDED (by which).

## Settled elsewhere — imported, not re-litigated (2026-10-21)

These were ruled in HYPERSAW (horde) before the spin-out and bind here.
Re-opening one is a brief to horde. Source: `SPINUP-BRIEF.md` and `intake/`.
- **Arp is its own project**, by the human's request in horde (2026-10-21):
  "the arpeggiator … should get its own repo and agent". Working name, public
  repository, and the scope "note generation home" were chosen by poll the
  same day.
- **horde ADR-190 A5:** a simple arpeggiator and the shared quantizer are in
  1.0; complex patterns, step sequencing and generators come after.
- **The note vocabulary** (`intake/note-vocabulary.md`):
  - identity is `NoteRef`-compatible, never a bare key;
  - exactly one terminal per identity;
  - pitch on the bus is canonical, so Arp emits base pitches.
- **The engine's terms** (`intake/engine-note-interface.md`): IF-1 (notes by
  id, sample-timed), IF-2 (pitch by id), IF-11 (host tempo and transport as
  input), VO-6 (mono/legato) and VO-12 (the pedal). Legato and the pedal's
  effect on voices are engine behaviour, not Arp's.
- **The scale** is horde's global setting (B260): root + 12-bit mask. Arp
  reads it and never owns it.
- **Tempo divisions** are horde's list, stored by name (`intake/tempo-divisions.md`).
- **Name:** user-visible names go through horde's B433 clearance before 1.0.

## D-000 — The spin-up survey (RATIFIED by poll, 2026-10-21 — see D-003)

Nine polls plus the brief's six open questions, 2026-10-21. The manifest is the
record. Rejected alternatives are kept here so they are not re-proposed.
- **Q1:** library + lab twin, no plugin. Rejected:
  - library only (no way to play patterns before horde integrates them);
  - + standalone plugin (shell, ids, host validation and name clearance, all
    earlier).
- **Q2:** rung 2 (thread + read-only verifier/critic). Rejected:
  - rung 1 (no independent eye on a core horde 1.0 depends on);
  - rung 3 (one small core, no seams, no bottleneck, about 15× the tokens).
- **Q3:** a pure note processor, as the brief defines it. Rejected: putting
  horde's adapter in the core (couples Arp to horde's engine, which conflicts
  with the FX-device use after 1.0).
- **Q4:** invariants first, goldens once the C++ exists. Rejected:
  - invariants only (an unintended pattern change that still keeps the
    invariants would pass);
  - goldens first (would enshrine defects; horde ADR-142's lesson).
- **Q5:** no port-pin; the C++ is the reference. Rejected: a lab pinned to the
  C++ (every change paid for twice, for a twin that is only for listening).
- **Q6:** provider to horde; consumer of FOUNDATIONS' note vocabulary when the
  C++ first touches it. Rejected: horde only, with a private NoteRef copy (a
  second vocabulary that drifts).
- **Q7:** no audit thread. Rejected: a one-off audit (there is no legacy arp to
  port).
- **Q8:** the brief's five tags: note-lifecycle, timing-transport, determinism,
  sr-blocksize-independence, held-note-logic. Rejected:
  - a sixth, `realtime-safety` (stays an invariant, not a knowledge category,
    until a lesson earns it);
  - three tags only.
- **Q9:** long-lived, medium autonomy: PR per batch, the human merges.
  Rejected:
  - low (every change live, too slow for the cutoff);
  - high (unattended batches).
- **Open 1, modes:** the brief's list, including seeded random. Rejected:
  - no random for 1.0;
  - more modes (converge/diverge, pinky): too wide for the cutoff.
- **Open 2, rate:** synced only for 1.0; free Hz after 1.0. Rejected: free Hz
  now (it needs a phase-anchor rule and a second timing invariant).
- **Open 3, pedal:** the pedal holds Arp's input, and Arp consumes CC 64.
  Rejected:
  - passing it through to the engine (its notes would pile up as VO-12 tails
    and smear);
  - ignoring it.
- **Open 4, restart: a PARAMETER with all three values** (chord from silence /
  on the bar / free-running). **The human chose this over the lead's single
  recommended rule** (chord from silence). Step timing stays on the transport
  grid in every value. Cost accepted: three invariant sets in M2.
- **Open 5, morph: ALL settings are morph targets.** **The human chose this
  over the lead's recommendation** (global, not morphed, in 1.0) and over
  "continuous only". Discrete settings switch at a threshold. The threshold,
  the grid alignment of a switch, and terminal safety under a switch are
  Phase A spec items (ROADMAP Q-A1, Q-A2). This adds "morph-driven discrete
  switch" to the terminal-path list (LIBRARY L0001).
- **Open 6, step sequencer:** decided at the post-1.0 gate. Rejected: pinning
  "extend the grid" or "its own lab" now.

## D-001 — Knowledge-loop forks (lead's default, 2026-10-21)

Candidate lessons go inline in LIBRARY (`tier: candidate`), not in a QUARANTINE
file. Reflection is enforced at session close by `/breakdown`. This matches
the fleet (Scape, Bulwark, Echo). Rejected: a quarantine file (no reviewer
cadence to drain it).

## D-002 — intake/ is pinned by hash (lead's default, 2026-10-21)

horde's `intake/MANIFEST` holds the sha256 of every handed-over file, and
`./verify`'s `intake_gate` goes red on any edit or unlisted addition. The
charter's "intake is read-only" is enforced, not just stated (the kit's gate
rule: assert the effective state). The gate reads horde's MANIFEST as written,
with repo-root paths, so it is an adaptation of Echo's gate, not a copy.
A re-pin is a human gate. Rejected: prose-only protection.

## D-003 — Manifest ratified (RATIFIED by poll, 2026-10-21)

The human ratified `project.manifest.json` as surveyed, by poll, with no
changes; it is now a protected path. In the same poll batch:
- The initial commit is pushed straight to `main` on the empty remote. There is
  no base branch to open a PR against; every later change is PR-per-batch
  (Echo's D-003 precedent). Rejected: commit locally only.
- The spin-up filings stay drafts until ROADMAP T-002. Rejected: filing both
  now from this session.

## D-004 — A pattern bank joins 1.0 (RATIFIED by poll, 2026-10-21)

The human asked for "a bank of patterns for the arpeggiation, like Ableton's
arpeggiator". This partly supersedes D-000 Open 1, which kept the brief's six
modes and rejected extra modes for the cutoff. Settled by poll the same day:
- **Contents: both kinds.** (a) Note-ORDER styles beyond the six modes, and
  (b) preset STEP patterns (per-step rhythm, rests, ties, accent, gate, octave
  jump) that play over an order style. Rejected:
  - order styles only (Ableton's shape, which has no step bank);
  - step patterns only.
- **Timing: a starter bank in 1.0, more after.** About 12–16 curated entries
  on a DATA-DRIVEN bank format, so growth after 1.0 needs no core change.
  Rejected:
  - the full bank in 1.0 (the biggest cutoff risk);
  - after 1.0 only.
- **Consequences:**
  - Every bank entry passes the same invariant suite (one terminal per note,
    grid, determinism).
  - Bank selection is a discrete setting, so it morphs under the Q-A1 rule.
  - Phase 0 now also surveys pattern banks.
  - Which entries ship is ROADMAP Q-A3.
- **Clean-room:** styles are specified as generic algorithms under our own
  names. Screenshots of other arps that the human shares are inspiration only:
  no names, preset names or UI text copied.
- The manifest's `scope_1_0.pattern_bank` records this. Editing a protected
  path is covered by this poll.
- Same poll: the spin-up filings are filed now (T-002), superseding D-003's
  "drafts until T-002". The horde notice states the bank.

## D-005 — What Phase 0 changes (recorded 2026-10-21; design rules PROPOSED for the Phase A spec)

The findings are in `docs/prior-art.md`, dated and cited.

**Reuse:**
- **Order and rhythm are orthogonal.** The order style yields a note stream,
  and the step pattern gates it. A rest does not consume a note. Pattern
  length is independent of the held-note count.
- **The two bounce variants are defined by period:** 2n−2 for ends once, 2n
  for ends twice.
- **Starter-bank candidates for Q-A3:**
  - order styles: ascend, descend, both bounces, as played, chord, random
    free, random no-repeat, converge, diverge;
  - about 8–10 step patterns that differ in kind (straight, off-beat, gallop,
    syncopated, accent-on-one, tie-legato, octave-jump, ratchet roll, sparse)
    rather than escalating one idea.
- **The integer-tick grid:**
  - 15,360 ticks per quarter makes every horde division exact (checked by the
    lead; 96 is the minimum);
  - the step tick comes from the absolute step index, never accumulated;
  - the block is the half-open window [start, end), every boundary in it
    fires, and offsets are never clamped.
- **One emitted-note table and one idempotent `release(NoteRef)`** as the only
  terminal path. Same-key overlap is ordered off-then-on at the same sample.

**Avoid:**
- running float position across blocks;
- frame-scheduled note-offs (the LMMS tempo bug);
- a wall-clock fallback when the transport is absent (use a deterministic
  sample-counter clock);
- unseeded or stateful-per-call RNG (draw from (seed, absolute step, lane));
- trusting a CLAP beat position without its beats and tempo flags (the
  clap-wrapper gaps);
- C `%` on negative ticks;
- ambiguous end-repeat definitions;
- copying any product's style names, preset names or UI text.

**Differentiate:**
- per-step probability (no arp we read documents it);
- swing defined unambiguously: the odd step on the absolute grid is
  displaced by a stated fraction of the step pair.

**Corrections the lead made to agent claims:**
- 15,360 is not divisible by 7;
- CLAP's 2³¹ beat factor does not convert exactly to 15,360 ticks, so it
  rounds once per block by a documented rule.

**Name:** high collision risk for "Arp" as a product name ("ARP" is a live
mark, almost certainly Korg's); low as an in-UI feature label. Keep it as the
codename; horde's B433 clears the public name. Directions are in the doc.

**For M3:** a logging probe in each target host, to settle what public
sources cannot (equal-timestamp event order, loop-point block splits, which
transport fields each DAW fills).

## D-006 — Four more features join 1.0 (RATIFIED by poll, 2026-10-21; ROADMAP Q-A4)

From the Phase 0 landscape, by one multi-select poll, the human took all four:
1. **Latch with two behaviours.** Replace: a new chord after a full release
   replaces the held set. Append: keys added while latched join it.
2. **Gate above 100 % (legato overlap).** A repeated key under overlap is a
   forced terminal at the next step (off-then-on at one sample). What the
   voice does is horde's engine (VO-3/VO-6).
3. **Per-step probability** in step patterns, drawn deterministically from
   (seed, absolute step, lane).
4. **Ratchets:** a step repeats 2–4 times within its length, and sub-steps
   are placed exactly on the tick grid.

Each adds spec rows, invariant tests with planted controls, and a morph rule.
The manifest's `scope_1_0` records them (a protected path, covered by this
poll). **Cutoff risk:** with D-004, the 1.0 surface has grown twice since
ratification. ROADMAP now says which of them yields first if the cutoff
tightens. Proposed: ratchets, then probability, since both live in bank data,
can ship as entries after 1.0, and need no core-format change if the format
reserves their fields now.

## D-007 — horde's trigger amendment kept; trigger output in 1.0 (RATIFIED by poll, 2026-10-21)

- **Provenance.** At 19:06 on 2026-10-21, horde's lead wrote a new bullet
  straight into this repo's uncommitted `SPINUP-BRIEF.md`, outside our
  mailbox (`integrations/hypersaw/`). The bullet is trigger output, per horde
  ADR-267 A1 (on horde's `lead-records-311`; read there, not copied). The
  human chose to **keep it**. It is committed here as horde's amendment to
  its own brief, attributed in this entry. The next notice to horde asks that
  later requests come through the mailbox (INTEGRATIONS §3, rule zero).
  Rejected: reverting and asking horde to re-file (the content is real, so
  only the route was wrong).
- **Trigger output joins 1.0** (the human chose this over the lead's
  "reserve the field, build after 1.0").
  - Step patterns carry a `trig` lane, 0–8. A firing step emits
    `Trigger{lane}` at its on-time, and trigger-only steps exist (SPEC §4.3,
    §8).
  - A trigger is a performance event: it has no history and no terminal.
  - Lane → action/impulse routing is horde's. The handoff shape is asked as
    **Q-H3**, the third question to horde.
- **Cutoff:** the third widening of 1.0 today. The ROADMAP's yield order
  becomes **ratchets, then probability, then triggers**. Triggers are last
  because horde's lead asked for them, so they serve the consumer directly.
- The manifest's `scope_1_0.trigger_output` records this (a protected path,
  covered by this poll).

## D-008 — Spec r2 after the independent critic review (recorded 2026-10-21; the position policy PROPOSED)

The Opus critic, sourced separately from the author, rated draft r1 **REWORK**
(13 HIGH). All findings are folded into DRAFT r2. The disposition of each is
in `docs/spec-review-r1.md`.

**Position policy (the critic's open question, answered by the lead,
PROPOSED).** When the host's reported position differs from Arp's prediction:
- within 1/16 beat, Arp **silently follows the host**. No notes are cut, and
  a once-guard keeps every grid step exactly-once.
- beyond that, it is a jump: release-all and re-anchor.

Rejected:
- r1's "keep our own count" (it drifts and causes false jumps about every
  12 s at a fractional tempo);
- "always follow, never jump" (a seek would double or skip steps
  unboundedly).

The human confirms this at spec ratification.

## D-009 — Note streams: Arp's notes tagged `arp`; horde tees direct notes; the pedal proposal (RATIFIED by poll, 2026-10-22)

horde filed `notice-note-stream` (seq 3, horde ADR-270) through our mailbox
(PR #6), from the human's wish "to send the arpeggiator to some oscillators
but not others". Each horde source gains a Both / Direct / Arp selector.

**By poll, the human ruled:**
- **Arp tags every NoteOn it emits `stream = arp`.** This is SPEC r2.2 §1,
  proven by the new lab check S1 with a planted control.
- **horde's shell tees the player's held notes to the engine as `direct`,
  before Arp.** Arp never echoes input notes.
  - Rejected: Arp passing the held notes through. That would make Arp a
    router, with echoed refs, their terminals, and switch-off rows, and it
    breaks the pure-note-processor core (Q3) that horde's FX device needs.
- **Proposed to horde (Q-H5): the engine's pedal (VO-12) sustains `direct`
  voices only.** Arp keeps consuming CC 64 as its input hold.
  - Rejected: no engine pedal while Arp is on (a pad cannot ring under the
    arp).
  - Rejected: the engine pedal holding everything (Arp's notes smear into
    tails, the very problem D-000 Open 3 rejected).

Our response, `integrations/hypersaw/response-note-stream.md` (seq 4), sits
beside the notice. Ball: HYPERSAW.

**A lesson from building it:** the smoke's event normaliser dropped the new
`stream` field. The S1 plant then "fired" only because every NoteOn looked
untagged, which is a vacuous pass. The clean run failing exposed it, and the
fix was to carry the field through the normaliser and the G1/D1 stream
comparisons. Recorded as LIBRARY L0002.

## D-010 — Scale quantize in horde's scale schema (RATIFIED by poll, 2026-10-22)

The human asked for "a scale quantize option that fits into horde's scale
quantization schema". The lead read horde's records rather than guess:
- B260 and B391: the global scale is `scaleRoot` plus `scaleDeg0..11` (legacy
  ids 116–128), lifted out of the bend quantizer;
- the ruling "the mask is the truth, the name is UI";
- `bend-lab.html`'s `quantise()`: a root-relative mask, ties toward the
  previous emitted step, and 18 named scales;
- ADR-112: movable-do "scale (offset)".

**By poll, the human chose:**
- **Scale source: global by default, own optional.** `scale_source` is
  `global` (horde's scale, read never owned) or `own` (Arp's `scale_root` and
  `scale_deg0..11`, in exactly horde's shape). Rejected: global only.
- **Modes: off / scale / chord_root.** `chord_root` is horde's movable-do for
  an arp: the scale shape is anchored on the lowest held key, and the root is
  ignored. Rejected: off and scale only.
- **Ties toward the previous quantized output**, as horde does, with the
  lower key when there is nothing before. This settles Q-A5's tie half and
  supersedes SPEC r2.1's "ties go down". Rejected: always down, which
  diverges from horde.

**What changed:**
- SPEC r2.3 §6, with new invariants Q2–Q4, each with a plant;
- `params.json`: `quantize` becomes an enum; `scale_source`, `scale_root`,
  `scale_deg0..11` and `ui_scale_names` (horde's 18) are added;
- the lab core and UI: an own-scale control, and horde's names on the
  simulated global scale.

The core's discrete-setting list is now derived from `params.json`, so a new
discrete setting cannot be missed. Our root-relative degree math already
matched horde's; the mode and tie rules are new.

**For horde:** an Arp preset may now carry its own `{root, mask}`. That fits
horde's own rule (consumers transmit `{root, mask}`). It goes in the next
notice as information, with no ask.

## D-011 — Chord + note order styles; per-step `pick`; the user pattern (RATIFIED by poll, 2026-10-22)

The human asked for "a couple modes that mix chords and notes".
- **They took all four offered styles:**
  - `chord_walk`: the chord, then a walk up;
  - `stride`: bass, then the rest as a chord, oom-pah;
  - `chord_between`: the chord between single notes;
  - `pairs`: dyads stepping up.
- **They added "build your own pattern"**, clarified by a second poll as:
  - **both notes and rhythm per step**;
  - **in 1.0, lab first**.

**The design (lead's):**
- **The four styles** are SPEC §4.2 rows with exact periods.
- **A per-step `pick` field** (`order` by default, or 1–8, low, high,
  chord) chooses which held note(s) a step plays. It exists in every
  pattern, not just the user's.
  - **Only `order` picks advance `m`**, so explicit picks thread through an
    order style without consuming it.
  - This makes "build your own" the general case: one step format serves
    the bank and the user.
- **The user pattern** is pattern id `user`, up to 16 steps.
  - It is **preset data**, not host parameters.
  - It is set off the audio thread into a preallocated, double-buffered
    slot, and swaps at the next step.
  - Its content does not morph; choosing it does.

**Rejected:**
- order-only or rhythm-only editors (the human chose both);
- after 1.0 or lab-only.

It is also the natural seed of the post-1.0 step sequencer (ROADMAP's
step-sequencer question).

**Cutoff:** this is the fourth widening of 1.0. The yield order becomes
ratchets → **user pattern** → probability → triggers. The human's poll put
the user pattern after ratchets and before probability.

**For horde (Q-H6):** how should a preset carry a module's small structured
blob? This goes in the next notice, together with D-010's own-scale note.

## D-012 — `landed`: the order and the timing of the presses (RATIFIED by poll, 2026-10-22)

The human asked for "as played (arp in the pattern of the notes as they
landed)". The existing `played` already steps in press order, so a poll
asked which was meant. The human chose **order and timing**, a new mode.
Rejected:
- order only (`played` already does it);
- order with repeats.

**The design** (SPEC §4.7; the lead's, with one rule PROPOSED):
- **Capture.** A gesture's presses are captured as `(key, vel, ch, q)`, where
  `q` is the nearest grid step from the first press, with ties rounding up.
  Repeats count, and presses that land on the same step form a chord.
- **Lifetime.** The phrase is a recording: it lives until H is empty, and a
  key released mid-gesture keeps its captured press.
- **Playback.** The phrase loops at `len`, anchored on its own first press,
  so `restart` does not apply. Step patterns overlay it, and `m` never
  advances.
- **PROPOSED (Q-A6):** `len` rounds up to a whole beat when the rate divides
  a quarter note.
- **Capacity:** 32 presses and 64 steps, preallocated.

This is the fifth widening of 1.0. It is an order style and data-light, so
it sits early in the yield order: it yields after ratchets, together with
the user pattern.

## D-012a — `shuffle` never repeats back-to-back (2026-10-22, at the human's request)

The human asked for "a random other (random without repeat notes)". The
`shuffle` order already plays every held note once per cycle in a seeded
random order (the shuffle-bag model from Phase 0). It allowed one repeat:
the last note of a cycle could equal the first of the next. SPEC §4.2 now
closes that with a deterministic rule: when a new cycle would start on the
note just played, its first two entries swap. So `shuffle` is "random
without repeats", and no back-to-back repeat ever occurs when 2 or more keys
are held. New invariant N2, with a plant. Taken as the plain reading of the
request; no poll was needed.

## D-013 — Spec r2.6 after the second independent review (recorded 2026-10-22; the `lastQ` reset PROPOSED)

The Opus critic, sourced separately from the author, rated the r2.3–r2.4
additions **REWORK** (5 HIGH, 8 MED, 4 LOW). All findings are folded into
r2.6; `docs/spec-review-r2.md` holds the per-finding disposition. The two
that change behaviour the human hears:
1. **The quantize tie memory resets at every release-all**, so every
   play-from-here sounds the same. This is PROPOSED, for the human to
   confirm at ratification.
2. **A scale morph switches root and degrees together**, as one group, with
   no hybrid scales mid-morph.

Also: horde ADR-169 must be read before Q-H6 is filed, because it may
already answer how presets carry module data.

## D-014 — `landed` deferred past 1.0; `octaves` becomes Ableton-style transposition steps (RATIFIED, 2026-10-22)

**`landed` is deferred.** The human said: "remove as landed and hold it for
after 1.0". This supersedes D-012 for 1.0. The design, the lab-build
lessons (the first-press snap-back fix) and the open loop-length question
are preserved in `docs/deferred/landed.md`. The last commit with the working
implementation is on branch `lab/chord-modes-user-pattern`, and is recorded
in that branch's trace. It is removed from the spec, params, lab core, smoke
and UI. D-012a (`shuffle` without back-to-back repeats) stays.

**Steps replace octaves.** The human said: "taking a cue from ableton …
instead of 'octaves' it should be 'steps' and there should be a step size
that defaults to 12 semis". By poll:
- **Transpose per repeat (Ableton-style)**: each full pass of the order
  style repeats shifted by `step_size`, for `steps` passes, then returns.
  Rejected: a merged range (r2.6's `octaves`, generalised).
- **The step size is in semitones or scale degrees.** `step_unit` is
  `semitones` or `degrees`; degrees count in-scale keys of the effective
  scale. Rejected: semitones only.

The settings are `steps` 0–8 (default 0), `step_size` −48…+48 (default +12)
and `step_unit`. This is SPEC r2.7 §4.7, with invariant X1. Order styles now
walk just the held keys; `chord` and `stride` lose their octave cycling,
because transposition supplies the range.

## D-015 — horde answered the spin-up and trigger notices (recorded 2026-10-22)

horde filed `response-spinup` (seq 2, 2026-10-21) and `response-triggers`
(seq 4, 2026-10-22) in its own tree (`integrations/arp/`). Both are
`ball: Arp`, "nothing owed". Read and recorded:
- **Q-H1 (the 1.0 bar) is answered.** It is horde's
  `docs/proposals/note-processor-1.0-bar.md`:
  - every note ends exactly once;
  - sample-exact against the transport, with time signatures as data;
  - no input gives no output;
  - the pedal and restart behaviour as ruled;
  - quantize stays in scale;
  - triggers never create history;
  - **CPU ≤ 2 % of a min-spec core**, within horde's modulation, morph and
    intent bus slice;
  - cutoff 2026-12-11.

  It becomes the M3 gate's checklist.
- **Q-H2 (consumption) is answered.** horde **copies our core into its own
  tree at our V1**, by a horde PR that records our commit hash. There is no
  submodule, package or lock file (horde ADR-269, after Sluice D-096). So:
  - the C++ core stays **self-contained and framework-free, buildable
    without horde**;
  - M3 ships **a file list** for horde to take.
- **Q-H3 (trigger lanes) is answered.** Our `Trigger{lane 1–8, sampleOffset}`
  is right.
  - horde shows the lanes as event sources "Arp · T1"–"T8".
  - horde stores any lane names in its own preset, as display text.
  - The lane→target routes are horde's patch data.
- **The routing request is acknowledged.** horde apologised, and everything
  now comes through our mailbox.
- **ARP name** noted for horde's B433.

Still open with horde: Q-H5 (the direct-only pedal) and Q-H6 (presets for
the user pattern and its library), which is ours to file after reading
ADR-169.

## D-016 — Time mode; the user-pattern library; step offset × pattern step size (RATIFIED by poll, 2026-10-22)

The human said: "we only created a sync mode and we need a time mode as
well", "save 'build your own' arp patterns as presets", and "replace the
static octave with step and step size in the build your own". By poll, at
`/wakeup`:
- **Time mode, in 1.0.** This supersedes D-000 Open 2's "free rate in Hz
  after 1.0".
  - `rate_mode` is `sync` or `time`.
  - In time mode, one continuous setting, `step_time_us` (10 ms to 2 s), is
    **shown both as ms per step and as Hz**.
  - It **fires from the key press** in either case, ignoring the host tempo
    and transport.
  - SPEC §2.6: a tick is one microsecond, so every timing formula applies
    unchanged and exact.
  - Rejected: transport-anchored time (the human chose the key press).
- **A user-pattern library.**
  - Named saved copies of user patterns. Recalling one loads it into the
    single user-pattern slot.
  - It is adapter and UI data, not core state.
  - The lab library lists patterns saved in the repo (`lab/patterns/`,
    format `arp-user-pattern/1`) and in the browser, with JSON
    export/import.
  - In horde, it lives in horde's presets (Q-H6).
  - Rejected: a bank-design-only save.
  - **First entry:** the human's "Broken chord stabs" (picks 1, 3, 2,
    chord, 1, 4, chord +1 step, 2), saved at their request.
- **The step offset.** The per-step `oct` becomes `step` (−8…+8), times a
  per-pattern `step_size` (−48…+48, default +12) in `semitones` or
  `degrees`.
  - With the defaults, `step ±1` is exactly the old octave, so the bank's
    "Octave leap" is unchanged.
  - The bank format gains `pattern_defaults`.
  - SPEC §4.7 now sums semitone and degree parts from the transposition
    and the step offset, in one stated order.
  - Rejected: per-step sizes, and a bare semitone offset.

**Scope:** this is the sixth and seventh widening of 1.0. Where time mode
and the library sit in the cutoff yield order is **not yet placed**: ask at
the next phase gate. The library is UI-side and cheap. Time mode is core
timing, with a new invariant TM1.

## D-017 — Spec r2.9 after the third independent review; a smooth step-time sweep (RATIFIED by poll, 2026-10-22)

The Opus critic, sourced separately from the author, rated r2.8 **REWORK**
(2 HIGH, 3 MED, 3 LOW). The per-finding disposition is in
`docs/spec-review-r3.md`.

The human's ruling on the critic's question: **sweeping the step time
speeds the arp up or slows it down smoothly from the step it is on**.
- The next step comes at `max(lastTick + L_new, changeTick)`, then every
  `L_new`: no gap beyond max(L), no burst, and the pattern position kept.
- Rejected: waiting and restarting the pattern, as a synced rate change
  does.

Also adopted:
- **restart is inert in time mode** (there are no bars in time);
- `rate_mode` applies at offset 0 of its block;
- the offset stages run per key;
- the user-pattern format rules;
- **one accepted behaviour change from r2.7:** with the global unit in
  degrees, a semitone step offset now applies before quantize.

The implementer's earlier reading of a step-time change (re-grid on
absolute multiples of the new length) is superseded.

## D-018 — Repeats; the chord stage with its own stream; then a functionality freeze (RATIFIED by poll, 2026-10-22)

The human said: "Two last things and then I think we're good to properly
freeze functionality". By poll:
- **Lock: no change.** The asked-for "lock" (keep playing the last chord
  until a new one) is the existing latch `replace`. The human chose to keep
  latch as it is.
- **Repeats.** `repeats` runs 0–16, and 0 means forever.
  - One repeat is **one full cycle of the whole pattern**: the step
    pattern, the order style through every held note, and the transposition
    passes, all coming round together.
  - The count runs from the gesture start. After the last repeat the arp is
    silent until the next chord.
  - Rejected: step-pattern passes; one pass through the held notes.
- **The chord stage.** Pre-arp intervals live in Arp, and **its output is
  its own stream**. The human's ruling: "I would like to be able to send the
  chord to oscillators independently as well (one gets the chord, the other
  gets the chord → the arp, etc.)". So:
  - SPEC §14 is a second processor before the arp: each held key plus up to
    6 shifts (−24…+24), in semitones (optionally quantized) or degrees;
  - its notes carry `stream = chord`, deduplicated with source counts;
  - the arp plays the chord set when the stage is on;
  - the stage works with the arp off.

  Rejected: only feeding the arp; and a separate module, which would lose
  "chord → arp" inside one stream graph.
- **Intervals:** up to 6 shifts, in semitones or degrees. Rejected: a shape
  list; both.

**For horde (Q-H7):** horde's per-source selector (ADR-270) must route a
third stream, `chord`, so that one oscillator can take the chord and another
the arp. A notice is drafted: `docs/filings/hypersaw-notice-chord-stream.md`.

**The freeze.** The human intends to **freeze functionality** once this
batch lands. From then on, 1.0 scope changes only by an explicit unfreeze
decision. Still to place at the next gate: where time mode, the library,
repeats and the chord stage sit in the cutoff yield order.

## D-019 — Spec r2.11 after the fourth independent review: chord notes behave like held notes; any press restarts repeats (RATIFIED by poll, 2026-10-22)

The Opus critic, sourced separately from the author, rated r2.10 **REWORK**
(4 HIGH, 6 MED, 4 LOW). The per-finding disposition is in
`docs/spec-review-r4.md`. The human answered its two questions:

1. **Chord-stage notes behave like the player's held notes.** They follow
   only the keys, the pedal and the latch, and ignore transport edges, the
   arp's on/off and the arp's notes.
   - This adds **`arp_enabled`**, a new setting, approved through this poll.
     `enabled` is now the whole module, and "chord on, arp off" is a chord
     generator.
   - Rejected: behaving like arp output (a held chord would retrigger at
     every loop and at play/stop).
2. **Any key-adding press restarts the repeat count**, under latch append
   and the pedal too. Rejected: only a fresh gesture.

**Structural fixes:**
- the chord mapping is stored per (held key, slot);
- T2 applies within one stream;
- spent repeat steps still consume the once-guard;
- an `exhausted` flag;
- dedupe by key;
- the chord stage has its own sounding table.

## D-020 — One quantize switch for the arp and the chord stage; the lab plays arp + chord by default (RATIFIED by poll, 2026-10-22)

The human reported "sustained notes layered over the arp" and "the scale
quantization doesn't really work on either the chord or the arp". The lead
reproduced both in the browser:
- **The sustained notes** were the lab's monitor of the raw held keys.
  "Listen to" defaulted to "all (direct + chord + arp)", and the direct
  stream is the untouched input, never quantized.
- **The arp's quantize worked**: C♯ and F♯ held in C major gave D, F, G.
- **The chord stage had a real bug.** Its `+0` slot was "h as played, never
  moved" (r2.11, a lead's choice adopted from a build gap), so C♯ sounded
  as C♯. Only the added intervals snapped.

**By poll:**
- **One quantize switch for everything Arp emits.** The arp's `quantize`
  governs the chord stage. While it is on, every chord key snaps, the
  played note included. `chord_quantize` is **removed**. Rejected: keeping
  separate switches.
- **The lab plays arp + chord by default.** Direct becomes opt-in, labelled
  "your raw keys, unquantized (horde's direct stream)". Rejected: arp only.

A bug fix under the freeze: it removes a setting and adds no new
functionality.

## D-021 — The listening questions settled; the whole bank ships (RATIFIED by poll, 2026-10-23)

Before ratifying the spec, the human accepted all seven proposed rules by
poll, each implemented and tested in the lab:
1. **Q-A1, morph:** a discrete setting takes the leading corner's value,
   switching only when it leads by 0.05, at the next step.
2. **Q-A2, restart under morph:** into `bar` or `free`, it re-aligns at the
   next step; into `chord`, it waits for the next gesture.
3. **Q-A5, pre-roll:** the arp plays during the host's count-in.
4. **r2 H2, tie memory:** `lastQ` resets at every release-all, so every
   play-from-here sounds the same.
5. **Q-A7, pick pass:** a pick takes the next order note's transposition
   pass.
6. **Q-A8, chord re-voice:** a shape change while holding swaps only the
   changed notes, at once.
7. **D-008, host position:** Arp follows the host silently within 1/16
   beat; beyond that it is a jump.

**Q-A3, the bank:** all 16 order styles and all 11 step patterns ship in
1.0. Factory presets that combine them are curated at M3 with horde's
preset work. Rejected: a curated subset now. The old "12–16 entries" target
predates the matrix and the user library.

## D-022 — The 1.0 spec is RATIFIED; Phase A closes (RATIFIED by poll, 2026-10-23)

The human ratified `spec/` (SPEC.md r2.12, params.json with 47 settings,
and the bank with 11 patterns) by poll, with no changes, after D-021
settled every open rule.
- **`spec/` is now a protected path.** Any change needs the human's gate
  and a decision record.
- **The lab stays editable** as the listening twin; its core must keep
  matching the spec, which the smoke enforces.
- **The functionality freeze (D-018) stands.**

Phase A's gate is met:
- the spec is ratified;
- the lab smoke is in `./verify fast`, with every detector proven on a
  plant;
- the listening questions are closed (D-021).

**Next: M1**, the self-contained C++20 core that horde copies in at our V1
(D-015).

## D-023 — The ratified spec is pinned by hash in ./verify (RATIFIED by poll, 2026-10-23)

The human approved, by poll, enforcing D-022's "spec/ is protected" rather
than only stating it:
- `spec/MANIFEST` holds the sha256 of `SPEC.md`, `params.json` and
  `bank/starter.json`;
- `./verify fast` runs `spec_gate`, which is red on any unpinned edit or new
  file under `spec/`;
- the intake pin and the spec pin now share one helper, `pinned_dir_gate`.

Both were proven on plants: an edit to SPEC.md, a new file, an edit to
params.json, and the intake pin after the refactor all go red; the clean
tree is green. A deliberate spec change is now three steps: the human's
gate, a decision record, and a re-pin of `spec/MANIFEST` in the same change.

## D-024 — Spec errata E1 and E3 approved; E2 fixed in code (RATIFIED by poll, 2026-10-23)

The M1a C++ build found three places where the ratified spec's text should
change (`docs/spec-errata.md`). The human approved two amendments by poll:
- **E1 (§2.3):** an input event or block outside the window is **refused
  and counted** (`badInput`), never an assertion abort. The audio thread
  must not stop.
- **E3 (§1.3):** the sounding table is 128 plus a **slack of 16** for notes
  released inside their own first sample, which the 1-sample minimum keeps
  alive. If the slack is full, the new on is refused and counted.

**E2 needs no amendment.** `prepare()` could not emit T10's offs; instead
the core keeps the owed offs in construction-time storage and delivers them
at offset 0 of the first `process()` after `prepare()`. The spec as written
(T10) holds, and no adapter call order can strand a note (critic M1a MED-2).

`spec/MANIFEST` is re-pinned in the same change, as D-023 requires.

## D-025 — M1b review: errata E4 and E5, the degree unit moves to M2, four core files join the structure list (RATIFIED by poll, 2026-10-23)

The independent critic review of M1b (T-004) found no HIGH and raised three
points that needed the human. Decided by poll:
- **E5 (§2.6), time mode stops at key release.** §2.5 said the time clock is
  idle while H is empty; §2.6 said it stops "when Arp is idle" (§2.4's idle:
  nothing held, sounding or pending), and the code and lab followed §2.6, so a
  trigger-only step still fired after the keys were released while a long-gate
  or tied note rang. Chosen: in time mode **no step is evaluated while H is
  empty** — no notes, no triggers — and notes already scheduled still end on
  time. Rejected: keeping the §2.4 idle (triggers would outlive the hands in a
  mode that is defined by the key press). Sync mode is unchanged.
- **E4 (§1.2), the id counter after `prepare`.** M1a's critic (LOW-A) asked
  that a new note never share a ref with a note still owed an off after
  `prepare`. M1b starts the counter above the largest owed id in that case;
  the spec said "starts at 0". Approved as an amendment (still deterministic).
- **The degree unit moves from M1b to M2.** Transposition steps and step
  offsets in scale degrees need the effective scale and the quantize stage,
  which M2 builds. M1b's gate covers X1 and ST1's semitone parts; M2's covers
  the degree parts. The lead made this move when starting M1b; the human
  approved it here, after the fact (critic M3: a gate changed without a record).
- **`./verify`'s structure list** gains `core/include/arp/pattern.h`,
  `core/include/arp/bank_data.h`, `tools/gen_bank.py` and
  `tests/core/test_m1b.cpp` (an edit to `./verify`, a human gate).

`spec/MANIFEST` is re-pinned in the same change, as D-023 requires.

## D-026 — M2a review: swing is latched per step pair (E6); TM2's gap rule counts grid positions (E7) (RATIFIED by poll, 2026-10-23)

The independent critic review of M2a found no HIGH. It found that a swing
change mid-run could let a ratcheted step's last sub-notes sound after the
next step's on (and retrigger it on the same key): each step's span is
frozen at its evaluation with the swing of that moment, while the next
step's on is computed later, possibly with a different swing. Decided by
poll:
- **E6 (§5.1, §9):** swing is **latched per step pair**. The even step reads
  it; its odd partner reuses it if the even step was the last one evaluated.
  The odd step's span ends at an even on, which swing never moves, so no
  step can spill into the next. Cost: a swing move applies up to one step
  later. Rejected: dropping a step's not-yet-started ratchets at the next
  step's on (immediate, but notes vanish when the knob moves); accepting the
  overlap (an audible retrigger at every swing automation point).
- **E7 (§2.6, row TM2):** "no gap longer than `max(L_old, L_new)`" is about
  grid positions before swing; with swing above 500 an on-to-on gap is
  longer by the swing delay. Wording only, no behaviour change.

`spec/MANIFEST` is re-pinned in the same change, as D-023 requires. The lab's
CORE follows E6 too (its smoke enforces it).

## D-027 — M2b review: chord dedupe by key (E8), repeats run out after release (E9), spilled ratchets dropped in time mode (E10) (RATIFIED by poll, 2026-10-23)

The independent critic review of M2b found no HIGH. Three points needed the
human; decided by poll:
- **E8, chord dedupe by key alone.** §14 (r4 M2) keys the chord set by key;
  the CH1 row said (channel, key). The code follows §14, and the row now
  matches. Rejected: (channel, key), which would sound two copies of one
  pitch from sources on different channels.
- **E9, repeats run out after release.** With no keys held the cycle length
  `C` had no period, and the code paused the count, so under restart bar or
  free an arp let go early fired its trigger-only steps until the next
  chord. Now the last non-empty `C` is kept and the count runs out, as §4.8's
  "then the arp stops until the next gesture start" intends. Rejected:
  pausing the count (triggers without end).
- **E10, spilled ratchets in time mode.** D-026's latch fixed swing, but a
  `step_time_us` change can still bring the next step's on before the
  previous step's pending sub-notes. Those are dropped at the next step's
  evaluation (none has started, so no terminal is owed). "At or after"
  includes a sub-note exactly at the on: in time mode it yields to the step
  at that sample, ahead of §1.1's pending-first order (found while building
  E10; it is the approved rule's literal reach, not a new choice). Rejected: accepting
  the retrigger; delaying the step-time change to the end of the current
  step (it would undo the immediate sweep from slow rates, D-016).

The lead also settled, as the literal reading needing no erratum: the swing
pair's "evaluated" is §2.5's (clock running and an anchor exists), so an
unanchored step does not latch swing, while a spent step (§4.8, a silent
rest with an anchor) does (critic L1). And G4's skip of
chord-stage NoteOn ticks (timed by input, not the grid) is replaced by an
exact check that each chord on lands on its input's sample, so no gate is
narrowed (critic L3).

`spec/MANIFEST` is re-pinned in the same change, as D-023 requires.

## D-028 — M2 re-check: a tapped chord sets its own repeat length (E11); a used-up arp stays silent through loops and Panic with no keys held (E12); the lab's CORE catches up (RATIFIED by poll, 2026-10-23)

A focused critic re-check of the M2 follow-ups (2b438f4) found no HIGH and
two repeat cases nobody had chosen, both about trigger-only steps:
- **E11:** a chord tapped and released before the next step never set the
  cycle length `C` (it was computed only at a step with keys held), so the
  first such tap fired trigger steps without end and later taps borrowed the
  previous chord's length. Chosen: `C` is set the moment H′ becomes
  non-empty, so any press, however short, has its own repeats. Rejected:
  ignoring a quick tap (before the first real chord, triggers would fire
  freely).
- **E12:** after the arp ran out with no keys held, every loop wrap, jump or
  Panic cleared `exhausted` and fired another full round. Chosen: T6 and T7
  clear it only while H′ is non-empty; with no keys held the arp stays silent
  until the player plays again. A loop or jump with keys held still starts a
  fresh round. Rejected: another round on every loop pass.
  Asked as a follow-up and chosen the same way: with no keys held, T6 and T7
  also leave `repeatSteps` alone, so a round in progress finishes and stops
  rather than restarting (rejected: one more full round).

The re-check also noted that the lab's CORE had not taken four smaller M2b
fixes, against §Domain ("its CORE must keep matching the spec"). The lead
ports them rather than recording an exception: no human exception is needed
to follow the charter.

`spec/MANIFEST` is re-pinned in the same change, as D-023 requires.

## D-029 — M3 starts: the notice to horde, sanitizers in CI, CPU reported in `verify full`, FOUNDATIONS through horde (RATIFIED by poll, 2026-10-24)

M3 (horde admission, T-007) began with horde's note-processor 1.0 bar as the
checklist (D-015). Decided by poll:
- **File `notice-m3` (seq 7) in horde's `integrations/arp/`.** It answers
  horde's seq-6 question: with the chord stage on, the played note goes out
  as `chord` too (SPEC §14, the +0 slot), so a source on Chord alone plays
  the whole chord. It asks Q-H6 (the user pattern embedded by value in Arp's
  module preset, per horde ADR-169), Q-H8 (does the bar's "no input, no
  output" cover triggers, which SPEC §2.5 fires with no keys under restart
  bar/free), Q-H9 (the face and undo as horde's work, from our settings
  table) and Q-H10 (who authors the factory presets).
- **Sanitizers in CI.** A `sanitize` job runs the core suite on Linux under
  ASan, TSan and UBSan (`tools/core_sanitize.sh`), a real gate: the bar asks
  for a sanitizer run, and ASan/TSan cannot start on the dev Mac.
- **CPU and memory reported in `./verify full`**, never gated (the human's
  standing rule, survey Q4): the Release benchmark prints its figures there.
  CPU follows horde's convention: this machine, × 4 derate as the min-spec
  heuristic, never called "min-spec verified".
- **FOUNDATIONS through horde.** FOUNDATIONS' own registry rule routes
  modules inside horde's deployable through horde (as MAW). Arp's note
  identity already follows horde's vocabulary (B92), so no direct brief is
  filed; the deferred item is closed. Rejected: a direct brief its resident
  would likely rule out of channel.

## D-030 — The worst case is optimised into the CPU budget, output byte-identical (RATIFIED by poll, 2026-10-24)

The M3a benchmark (Release, Apple M3, horde's x4 min-spec heuristic) put
every musically plausible load inside horde's 2 % slice (the heaviest, a
16-key chord through a 6-shift chord stage, about 0.5-1 % after x4), but a
deliberately capacity-maximal case (112 chord-stage notes, ratchet 4, 1/64
at 999 bpm, about 60,000 events a second) at about 11-12 % after x4. The
time is in linear scans of the sounding table and the per-block event sort.
Chosen: optimise those hot paths so even the extreme case fits, with the
output proven byte-identical (the invariant suite plus a before/after
event-stream comparison). Rejected: reporting it to horde as-is (it leaves
a known overrun in a module about to ship); capping events per block (a
behaviour change needing an erratum).

**Correction to D-030 (2026-10-24, lead, from the M3b trace).** The M3a
benchmark built user patterns for three scenarios but never installed them,
so its "worst case, ratchet 4" ran at ratchet 1 (about 60k events a second).
With the pattern installed (about 239k events a second) the pre-optimisation
core cost **45-52 % after x4**, not "about 11-12 %". The choice stands and is
met: after M3b the true worst case is **1.2-1.5 % after x4** on both int128
paths, output byte-identical to the M3a core (`traces/2026-10-24-m3b-cpu-optimisation.md`).

## D-031 — The multi-channel eviction load joins the CPU budget; optimise further (RATIFIED by poll, 2026-10-24)

The independent critic review of M3b (PR #23) found no flaw in the
byte-identical claim (35,000 differential sessions against the M3a core, no
difference) but found loads heavier than the benchmark's "worst case": 32 keys
over 16 MIDI channels (MPE-style) with the chord stage on at 1/64 @999 bpm
overfills the note table, so every new note evicts the oldest (about 4 %
after x4); the same on one channel retriggers every step (2-2.25 % after
x4). Chosen: add both loads to the benchmark and optimise until every
scenario, these included, is within 2 % after x4, output byte-identical
again. Rejected: recording the benchmark's scenario as the worst case and
reporting the eviction load to horde as a known extreme. M3b's "true worst
case" wording in D-030's correction is superseded: it was the benchmark's
heaviest scenario, not the true worst case.

CI on PR #23 was also red: the digest records 6 fewer runs on Linux g++ than
on macOS clang, so it is not yet platform-independent; the rework fixes the
cause without weakening the check.

## D-032 — Dense host input: optimise the two hot spots, then publish the input rate that fits (RATIFIED by poll, 2026-10-25)

A fresh critic re-check of the M3b rework (PR #23) found no HIGH. Every load
built from settings alone fits horde's 2 % slice (heaviest 1.84 % after x4,
not the bench's 1.3-1.4 %: the bench lacked a 128-note ratchet-4 load and
block 16), but dense incoming notes do not: a 32-note chord re-struck at
every 1/64 step at 999 bpm (about 17,000 note events a second) costs
2.1-2.3 % after x4, and floods of presses on new keys 3-5 %. The causes: a
full chord-stage pass for every sample that changes the held set, and an
O(refs^2) distinct-key count in noteOn. Chosen: fix both (a per-key ref
count; an incremental chord-stage update), output byte-identical, then
measure and publish in the readiness notice the input rate that stays within
2 % after x4. Rejected: publishing a limit with no code change (leaves cheap
wins unclaimed); demanding any input fit (open-ended structural work for
pathological floods). The same follow-up restores the digest coverage the
rework's session fingerprint lost (three G5 band-edge sessions merged into
one replay key).

## D-033 — The readiness notice quotes 1,300 incoming note events a second, with 10 % headroom (RATIFIED by poll, 2026-10-25)

The M3c critic found the heaviest settings-only load understated (a
chromatic own scale keeps all 128 chord keys distinct: 1.68-1.69 % after x4,
two-word path, 192 kHz, block 16). Over it, 2,500 incoming note events a
second reads about 1.90 % after x4: inside horde's 2 % slice but only 5 %
under it, and the figure moves 0.05-0.1 % with machine state. Chosen: quote
**1,300 events/s** (x4 ≤ 1.8 %, 10 % headroom) on the heaviest load, and show
alongside it the measured edge (3,600) and the room on ordinary loads (9,000
on load A, far more on typical ones). Rejected: quoting 2,500 with a 5 %
margin. Even 1,300 is far beyond human playing.

## D-034 — horde answered seq 7 and Q-H5 (recorded 2026-10-27)

horde filed `response-m3` (seq 8, 2026-10-25) in its tree (`integrations/arp/`),
`ball: Arp`, nothing owed until our readiness notice. horde's human answered
by poll (their ADR-282):
- **The tee** (our seq 4): confirmed. horde copies the player's input to the
  engine as `direct`, before Arp; Arp never echoes input.
- **Q-H5:** yes, the engine's sustain pedal holds `direct` voices only once the
  stream behaviour is built (their RC-6.7, round 36); `chord` and `arp` voices
  are held by Arp's input hold. Nothing changes in horde's 1.0 until our core lands.
- **Q-H6:** yes, and per corner. The user pattern rides inside Arp's module
  preset, embedded by value as one `arp-user-pattern/1` blob (their ADR-169),
  and each morph corner may carry its own, flipping at the morph threshold.
- **Q-H8:** yes. The bar's "no input, no output" row is about notes; trigger
  lanes may keep firing with nothing held under restart bar/free (SPEC §2.5).
  horde amends the row.
- **Q-H9:** the face and the undo are horde's (one undo step per control
  gesture; a trigger makes none). They need from us each setting's key,
  display name, unit, range, default and morph class, plus any display format
  beyond the unit (a division name, a note name), in `spec/params.json`.
- **Q-H10:** Arp authors its factory presets (the init and the starter bank) as
  horde preset files. horde owes us the format first (their B550), as a notice.

## D-035 — `spec/params.json` gains display names and formats for horde's face (RATIFIED by poll, 2026-10-27)

horde builds Arp's face and undo (D-034, Q-H9) from our settings table. The
table had keys, ranges, defaults and morph classes, but no display names and
few units. Approved by poll as purely additive metadata: every setting gains a
`label` (its display name), and where needed a `unit`, a `display` format
(swing permille shown as a percentage, the own-scale root as a note name, the
rate as its division name, repeats 0 as ∞) and `value_labels` for every enum
value. No key, range, default, kind or behaviour changes (proved field by
field against the ratified file). A new check in `tools/core_params_check.py`
requires all of it, with a plant. The lab's embedded copy is regenerated and
`spec/MANIFEST` re-pinned in the same change, as D-023 requires.

## D-036 — Velocity and gate randomness with a shared curve: a recorded exception to the freeze (RATIFIED by poll, 2026-10-27)

During M3's listening sign-off the human asked for velocity and gate
randomness sliders. Functionality is frozen for 1.0 (D-018); the human lifted
the freeze for these alone, by poll. Chosen:
- **`vel_random` and `gate_random`, 0-100 %:** each arp note's velocity or
  gate-derived length moves up or down by up to that share of itself
  (symmetric around the setting, so the average feel stays put), clamped to
  1-127 and to the 1-tick minimum (SPEC 5.2), with the ratchet cap kept.
- **`random_curve`, 0-100 %, shared by both:** 0 = uniform; toward 100 the
  values cluster near the setting (the mean of four byte-draws), like a human
  player. Rejected: a bipolar curve reaching toward the extremes; a separate
  curve per slider.
- **Determinism by construction:** one seeded draw per note per lane (lanes
  3 and 4), positioned by `kAbs`, the ratchet sub-note and the note's index
  in style order, so output is identical at every block size and rate.
  Chord-stage notes are never randomised (they follow the hands).
- **Defaults 0**, so the output is byte-identical to the core without them;
  the committed digests prove it.

Spec: §4.4, §4.9 (new), §5.2, §10 lanes, row RN1; `spec/params.json` gains the
three settings (50 in all). `spec/MANIFEST` is re-pinned in the same change.

## D-037 — The human's listening sign-off on the shipped core; post-chords after 1.0 (RATIFIED by the human, 2026-10-27)

**Listening sign-off (horde's bar §6).** The human listened to 18 scenarios
rendered from the SHIPPED C++ core (`tools/render_listening.sh`,
`lab/listen.html`; deterministic, 0 allocations in `process()`): 16 "sounds
right" at once, and 2 "not sure" that became "sounds right" after
explanation:
- **Triggers (piece 14):** the clicks are the renderer's stand-in; in horde a
  trigger is a signal event (lane 1-8 at a sample offset), never a sound.
- **Dense (piece 16):** the buzzing "squeak" is the `roll_end` pattern's
  4x ratchet inside a 1/32T step at 174 bpm, a note every ~7 ms (~139 Hz),
  heard as a pitch. Arp does exactly what the pattern says; no rule limits
  audio-rate ratchets (considered and not chosen).
The velocity and gate randomness sliders (D-036) get their own listen when
they land; this sign-off covers everything else in the 1.0 feature set.

**Post-chords (the human's idea): after 1.0, by poll.** Chords layered on top
of the arpeggio's notes (rather than before it, like the chord stage), able
to quantize to the scale or not, with chance sliders for the chord and for
each interval. Recorded in ROADMAP "After 1.0" with these notes; designed and
prototyped in the lab once 1.0 ships. Rejected for now: a lab-only prototype,
or lifting the freeze again ahead of horde's cutoff.

## D-038 — The input limit with randomness on: re-measure on a quiet machine, then quote one figure (RATIFIED by poll, 2026-10-27)

With all three randomness settings at 100 the heaviest settings-only load is
the 112-note, ratchet-4 chord, at an estimated 1.80 % / 1.91 % after x4
(native / two-word), so the 1,300 events/s quoted under D-033 (10 % headroom
on B+/B++) no longer holds for every setting. The figures were measured on a
busy machine and scaled, so they are estimates. Chosen: ship the sliders with
the estimate labelled as such (`docs/horde-copy-in.md`), and **before the
readiness notice goes to horde, re-measure on a quiet machine and quote one
input figure that covers every setting, randomness included**. Rejected:
quoting 1,300 with a randomness exception; optimising the two-word path first
(unknown gain). Every settings-only load still fits the 2 % slice (D-031).

## D-039 — Inside one sample, an input comes first; G4 covers causes more than two samples apart (erratum E13, option C; RATIFIED by the human, 2026-10-27)

The randomness edge fuzz showed a step played differently at 44.1 kHz after a
transport restart. That was the test host's, not the core's: it replayed
stops at rounded samples, so the rates saw different input. The host was
fixed and G4 made strict over the fuzz (PR #30, merged into `m3/randomness`;
lands on main here).

Its critic then found a real gap: nothing ordered an INPUT against an off,
pending on or grid step on the same sample. The core handles the input first,
and whether two events share a sample depends on the rate, so near such a tie
a step can read a different held set at 44.1 kHz than at 48 kHz.

- **First choice, by poll: (A) "earlier in the music first"**, the input
  first on an exact tie. Implemented, then **reversed** after its critic
  showed what the poll had not: a chord pressed exactly on a beat plays that
  beat under (A) only if the host rounds the event's time DOWN (at 44.1 kHz
  every other 1/16 at 120 bpm lies on a half sample), and how DAWs round is
  unknown.
- **Final, by poll: (C), input first within its sample** (no output change;
  the four digests are identical to before). A chord on the beat plays that
  beat under any host rounding; a known answer pins it at round-down, nearest
  and up, with the (A) order as its plant.
- **G4 is narrowed and stated truthfully:** it covers events whose causes lie
  more than **two** samples apart at every rate. That is the reach of a host
  that rounds down, to the nearest or up. "One sample" (the poll's wording)
  was too narrow, since a nearest-rounding host reaches 1.5 samples. That
  correction was the lead's, within the human's choice; it changes no
  behaviour. A cause is defined in the G4 row. §1.1 is clarified. The
  near-ties at 209 bpm and 97 bpm are pinned as documented cases outside G4.

Rejected: (B) step first (a chord on the beat misses it at every rate); the
distance measured on delivered samples (it hides the host's rounding).
SPEC §1.1 and row G4 amended; `docs/spec-errata.md` E13 applied;
`spec/MANIFEST` re-pinned.

## D-040 — horde's two-arp brief and preset format answered: `arp` plus an instance number; the two-arp preset split after 1.0; every enum carried by name (RATIFIED by poll, 2026-10-28)

horde filed two messages on 2026-10-27: a post-1.0 brief for two arps behind
one chord stage (seq 9, Q-H11 to Q-H13), and the preset format for our
factory presets (seq 10, B550). Our replies are seq 11 and seq 12, beside
them in `integrations/hypersaw/`.

- **Q-H11 (facts, no poll):** the shipped core has no global state. Its only
  statics are compiled into test builds alone. Seed, draws and step clock are
  per instance. Output ids are a per-instance counter, so two cores collide
  on ids. The chord stage lives inside the one `Core` object, so separating
  it so it feeds two arps is post-1.0 work. **1.0 changes nothing.**
  - The chord set depends on more than the `chord_*` keys: also the arp's
    `quantize`, scale settings, the global scale, `latch`, the pedal and
    `enabled` (SPEC §14). Two arps share a chord set only if all of these
    match.
  - With 1.0 as it is, horde can already leave Arp 2's `chord` stream
    unrouted, so no chord note sounds twice. This holds under the conditions
    in reply item 7: the same input, the same panic, reset and prepare
    calls, and the same morph resolution on both cores.
- **Q-H12, by poll:** agree with horde. The tag stays `arp`, and horde stamps
  the instance number; identity is (instance, id).
- **Q-H13 presets, by poll:** whether one preset per arp or one for both, and
  where the chord stage's settings live, is decided in the post-1.0 design.
  Triggers and the user pattern are per arp (facts).
- **Preset format, by two polls:** horde's format stores enums by index.
  - `pattern` (bank ids plus `user`) and `rate` (division names by length)
    are not append-only lists. Adding a bank pattern shifts `user`'s index,
    and adding a division shifts the shorter ones. The first poll chose to
    ask horde for names over freezing the lists.
  - The critic then found that our ratified `spec/params.json` `note` already
    says "Enums are stored by NAME", for all 11. The second poll chose to
    ask for **all 11 enums by name**, which keeps that line true without a
    spec amendment.
  - We suggested the names travel beside the `Preset`, as ADR-294 does for
    blobs; the shape is horde's.
  - Names protect presets, not automation. A stepped host value is
    index / (n − 1) (IF-11), so any enum list that grows, even at its end,
    moves its automation values. We raised this with horde as theirs to
    answer.
  - We keep the nine literal enum lists append-only only so that code
    reading an index never sees an old value change meaning.
  - We asked horde what `basis` a factory preset carries (we proposed 0).
  - We corrected the key count to 50 (D-036 added three).

Rejected:
- freezing `pattern` and `rate` by appending out of natural order (a spec
  amendment that keeps index storage);
- names for those two only, which would contradict the manifest's "stored by
  NAME" line for the other nine.
Names keep both our manifest and the "divisions are stored by name" rule
literal. Factory presets wait on horde's
answer to items 2 and 3.

## D-041 — The CPU re-measure of 2026-10-29 is not quotable; re-measure on an idle machine, then decide (RATIFIED by poll, 2026-10-29)

D-038's re-measure ran on 2026-10-29. The machine was not idle: load 1.8–2.5
and the battery charging. It read above every earlier figure.
- **Two-word path:** B++ with all three randomness settings at 100 reads
  2.08 % after x4 at 192 kHz, over the 2 % slice (3 of 195 settings-only
  configurations).
- **Native path:** worst 1.93 %.
- **Loads without randomness:** about 11 % above 2026-10-25.
- **D-039's share:** a side-by-side A/B against the pre-D-039 core (e1dbd3c,
  thread CPU time, alternated three times) puts it at x1.015–1.020. The rest
  shows up in both builds, so it belongs to the machine or the session, not
  to code.
- The 2026-10-27 randomness estimates were scaled from a busy machine, and
  they under-read today's figures.

**Chosen:** re-measure on an idle machine before deciding anything:
- a fresh restart;
- charging finished;
- nothing else open;
- load under 1.

The run is the full `tools/core_bench.sh` and the same A/B.

**Rejected for now, and the options if idle still reads over the slice:**
- optimise the two-word randomness path;
- quote the input figure with an exception (randomness high, 96 kHz and up,
  two-word build);
- cap the randomness cost by a spec change.

Evidence: `traces/2026-10-29-cpu-remeasure-1.md`.

## D-042 — The quoted input limit is 1,000 events/s with every setting; D-033's 10 % CPU margin is dropped (RATIFIED by poll, 2026-10-29)

D-041's idle re-measure ran at 12:00 on 2026-10-29: a fresh restart, the
battery charged, OneDrive paused.
- **The quiet rule was raised to Maw's** (1-minute load < 1.5, 5-minute
  < 2.0), by the human's choice. This Mac idles near 2 with Claude open.
- **Timing:** the full bench ran twice, once by wall clock and once by
  thread CPU time.

**Settings alone fit the 2 % slice on both paths** (0 of 195 over):
- the worst is 1.79 % native and 1.91 % two-word by wall clock (B++ with
  randomness 100, 192 kHz, block 16); one noisier CPU-time pass read the
  112-note randomness chord at 1.97 %;
- D-039's cost is x1.004-1.02 (an A/B against `e1dbd3c`, three runs each;
  the low end is at 44.1 kHz);
- D-041's 2.08 % was the busy machine.

**No single figure keeps D-033's 10 % margin (x4 ≤ 1.8 %) and covers every
setting.** With randomness at 100, the heaviest loads use the margin before
any input arrives. The binding shape is 4 keys re-struck over and over, on
B++ with randomness, two-word, 192 kHz. It reads 1,461 / 1,416 / 1,415
events/s, over three runs and both timings. A new bench family covers the
112-note randomness chord, the heaviest two-word load: 2,782-2,845 events/s
(`benchOnly`, so both pinned digests are unchanged). Two single-configuration
readings lower than the binding figure (456 and 1,532) are taken as
scheduling, not cost:
- the 456's four re-runs read 11,300 and up;
- one re-run of the 1,532's family read 1,976, in a different configuration.
That is a judgement, not a proof.

**Chosen, by poll:** quote **1,000 incoming note events per second with every
setting, randomness included**, inside the 2 % slice (x4, not min-spec
verified), both paths, 44.1-192 kHz. D-033's separate 10 % CPU margin is
dropped.

**The margin, which the critic showed and the human chose to state plainly
(second poll):** 1,000 is about 30 % below the lowest edge in events, but
input costs little.
- On the tightest case (two-word, 192 kHz, randomness 100 on B++), 1,000
  events/s reads about 1.97 % x4. That leaves about 1.5 % of the slice,
  inside the roughly 3 % run-to-run movement.
- The settings alone already leave only about 4.5 %, so a lower figure
  would barely help.
- The notice says this, and it says what is measured and what is inferred:
  - each edge is a straight line between measured rates;
  - "every setting" assumes input adds the same way on loads that have no
    input family;
  - blocks under 16 samples were not measured.
- A fast player sends about 40 events/s.

**Rejected:**
- quoting the measured edge, 1,400, with no margin at all;
- lowering the quote to 500 (about 1.94 % at the tightest case: still within
  noise);
- keeping the 10 % margin with two figures (about 1,100 with randomness off,
  none with randomness at 100 on the heaviest loads);
- optimising the two-word path first.

Supersedes D-033's 1,300. Recorded in `docs/horde-copy-in.md`, "The quoted
input limit".

## D-043 — The user-visible name is a plain descriptive label, "Arp" / "Arpeggiator", not a brand (RATIFIED by poll, 2026-10-29)

Phase N's name clearance (horde B433) asks what the user sees. Arp is not
sold on its own; it is a section of horde.

**Chosen, by poll:** a plain descriptive label, like horde's ECHO ruling, and
no brand name.

**The knockout screen** (US only, `docs/prior-art.md`, "Re-scan 2026-10-29")
reads LOW for this use:
- Korg's live ARP marks are class 15, "music synthesizers";
- its class 9 software application was withdrawn in 2018 after AARP's
  opposition (TTAB 91240731);
- "arpeggiator" is the feature's ordinary name.

Korg's unregistered use of ARP on software and AARP's class 9 policing both
make an "ARP" brand riskier. Neither touches a descriptive label.

"ARP" as a brand stays HIGH and forbidden.

**Recommended to horde with the readiness notice:** "Arpeggiator" as the
section title, "Arp" as a short label, no all-caps "ARP" logo or device, and
"ARP" never as a product or pack name.

**Rejected:**
- a distinctive brand name (Phase 0's directions stay on file if one is ever
  wanted);
- asking horde first, since its ECHO ruling already set the pattern.

**Go/no-go (Phase N gate), by poll, 2026-10-29: GO** on the label. The EU
and WIPO registers and counsel stay open before any commercial release
(horde B433).

## D-044 — Arp gets its own randomize, for horde's Random page: a recorded freeze exception (RATIFIED by poll, 2026-10-29)

horde's brief (seq 10, `integrations/hypersaw/brief-arp-randomize.md`, horde
ADR-321) puts an Arp level on horde's Random page in 1.0. It asks whether
Arp declares its own randomize (horde passes through, as for Sluice and
Shriek) or is drawn generically.

**Chosen, by poll:** Arp declares its own. This is a new feature, so it is
a **freeze exception** (as D-036 was), recorded here.

**Scope, by poll: settings only.**
- **Two verbs,** matching horde's page: **structure** (order, pattern, rate
  and mode, restart, latch and the like) and **values** (gate, swing,
  velocity, the randomness amounts, steps and the like).
- **Seeded and deterministic.**
- **Honours horde's chaos amount and locks.**
- **Off the audio thread,** producing new settings only.
- **The build-your-own pattern's steps are not drawn.**

**Still to design (the next step, with its own critic):**
- the exact class of each key;
- the never-draw set (for example `enabled` and anything that would break a
  song's timing);
- the musically safe draw ranges;
- the API.

**Rejected:**
- generic drawing by horde, with classes added to `params.json`;
- answering in a reply only;
- also generating the user pattern's steps (more reach, more work before the
  cutoff).

## D-045 — "Ableton" leaves our forward-facing text; history keeps it (RATIFIED by poll, 2026-10-29)

The clean-room rule says we use our own names. "Ableton" appears in:
- the spec's §4.7 heading and header note;
- a `params.json` note;
- the README;
- the lab's UI text and a code constant;
- the manifest.

**Chosen, by poll:** replace it there with neutral descriptions ("the
pattern repeats, shifted"; "piano-style computer keys"). Leave DECISIONS,
the traces and `docs/prior-art.md` as they are: they record what the human
said and what was studied.

The spec and `params.json` are protected and pinned, so this poll is the
human's approval for that wording-only amendment and its re-pin. No
behaviour changes.

**Rejected:**
- the non-protected files only;
- leaving it.

## D-046 — Goldens: the bank patterns now, the presets later (RATIFIED by poll, 2026-10-29)

The roadmap cuts goldens per pattern and per preset at the human's gate.

**Chosen, by poll:**
- pin each bank pattern's output now, since the sound is signed off (D-037);
- protect the goldens from then on;
- cut the preset goldens once the factory presets exist.

**Rejected:** cutting both together after the presets.

## D-047 — Smaller rulings of 2026-10-29: scale names asked of horde; Phase N's rest before public release (RATIFIED by poll, 2026-10-29)

- **Named scales for Arp's own scale (the manual's OPEN item):** ask horde,
  in our randomize reply, whether Arp's page mirrors horde's named-scale
  control. The OPEN note stays until then.
- **Chasing horde:** the same reply reminds horde that the factory presets
  wait on its answers to our seq 12 (enums by name, `basis`).
- **Phase N's remaining checks** (prior-art re-scan, patent/IP pass, the EU
  and WIPO registers): after the readiness notice and before any public
  release. They do not gate horde's admission.
- **Housekeeping:** five merged, clean worktrees removed (the human's OK).

## D-048 — The randomize design's open questions answered; phase 2 approved (RATIFIED by poll, 2026-10-29)

The design (`docs/design/randomize.md`, PR #42; three critic rounds, the
last a PASS) asked the human twelve questions. The answers, by three polls:

**As recommended:**
- the rate and the own-scale settings are locked by default. Unlocked, a
  rate stays in its family (straight, dotted, triplet) and a scale draws a
  named scale and a root;
- `latch` is never drawn;
- chaos 0 follows horde's law: back to home, and no change when home is the
  current sound;
- the table lives in a new `spec/randomize.json`, so `params.json`'s hash,
  every preset's version, stays put;
- Values re-rolls the seed (the once-only shuffle repeat or skip is
  accepted, stated for a fixed seed);
- "repeat forever" never becomes a count, and a count only moves up;
- the draw never lands on Build-your-own, Trigger pulse or Bar trigger, and
  a home already on one is kept;
- phase 2 adds a lab Randomize panel;
- amount nesting is exact per verb, with Both's two exceptions documented.

**Changed from the recommendation:** the chord stage's on/off switch
(`chord_enabled`) **can be drawn**, as structure. The design is to work
through its consequences for horde's routing and the terminals, and to
propose any guard as a question.

**Phase 2 approved by the same poll:**
- the protected-spec amendment: a new SPEC §15 and `spec/randomize.json`,
  re-pinned;
- the core implementation with RZ1–RZ15 and their plants;
- the randomize digest added to Linux CI;
- the lab panel;
- the final reply to horde. It is shown to the human in the PR before it is
  filed.

## D-049 — Randomize phase 2's implementation rules approved (RATIFIED by poll, 2026-10-30)

While implementing SPEC §15 (PR #43), the randomize session settled rules
the design had not covered and put them to the human. All approved as
recommended:
- **Large transpositions:** when home has more than 3 transposition passes,
  a click keeps home's step size and unit rather than drawing new ones.
  Otherwise one click could reach +144 semitones. The session wrote this
  into §15 before asking; this poll is the human's approval.
- **Chaos 0:** settings return to home and no safe band applies. If a lock
  keeps the current unit and home's interval is in the other unit, the
  current interval stays.
- **Must change:** it moves the rate within the current rate's family, and
  it applies to randomize-patch (Both), not only to Structure.
- **The chord stage's on/off** is an ordinary draw, about one Structure
  click in ten at horde's defaults. It is never turned off while the arp is
  off. Its weight in `spec/randomize.json` is the knob if listening says it
  flips too often.
- **Listening:** the lab's Randomize panel is tuned by ear after #43 merges,
  and any weight changes come as a follow-up.

## D-050 — Stochastic pattern blending under morph: a freeze exception for 1.0 (RATIFIED by poll, 2026-10-30)

The human asked for "an element of stochastic blending to the morph between
arp patterns". Today horde's morph resolves `pattern` like any discrete
setting: the leading corner's value, with 0.05 hysteresis (SPEC §9, D-021),
so Arp sees one pattern and never the other corners or the weights.

**Chosen, by poll (each the recommended option unless noted):**
- **When: unfreeze for 1.0** (not the recommendation, which was to record it
  for after 1.0). A **freeze exception**, as D-036 and D-044 were. The cost
  was stated before the choice: a spec amendment, a change to horde's
  interface, core + lab + tests, all before the 2026-12-11 cutoff, with the
  factory presets and the readiness notice still ahead.
- **Granularity: every step.** Each step independently plays one corner's
  pattern step, by a seeded draw; a corner's chance is its morph weight.
- **Scope: step patterns only.** The order style, rate and every other
  discrete setting still switch the ordinary way (D-021).
- **Weights: horde's corners drive it.** Up to four patterns. horde sends
  every corner's pattern settings and the four weights; this is an interface
  change, briefed to horde once the design is settled.
- **Order of work:** (1) this decision and a ROADMAP item; (2) a "stochastic
  blend" morph rule in the lab, to hear it before anything is specced;
  (3) a design note with the open questions put to the human (ties across
  corners, patterns of different lengths, which settings travel with a
  pattern, the user pattern, the draw lane); (4) a SPEC amendment for the
  human to ratify; (5) core, invariant tests with plants, the brief to horde.

**What is not decided here:** every rule in (3). The lab prototype picks a
provisional rule for each, labelled as such, and the design note asks.

## D-051 — horde's seq 14 folded in; the order of the remaining M3 work (RATIFIED by poll, 2026-11-02)

**horde's answers (seq 14, horde ADR-351):**
- **Enums by name only:** a `names` map beside the `Preset` in horde's corner
  record holds the 11 enum keys, and they are not also in `absolute`. An unknown
  name is a refused load.
- **`basis`:** 0 for the 7 continuous keys of a factory preset.
- **Arp's own scale** uses the same named control as the song scale, on our 18
  names; a mask matching no name reads "custom". The control is horde's.
- **Randomize bounds:** horde asks for the optional per-key bounds (ADR-318).
- **Automation when an enum list grows:** open at horde (B604). Our literal lists
  stay append-only.

**Chosen, by poll (each the recommended option):**
- **Order:** settle the blend first, then write the presets once. The bounds go
  alongside.
- **Bounds approved:** optional per numeric key, clamped to the legal range; with
  none given the output is byte-identical. This approves the interface change and
  the SPEC §15 amendment. Edge cases come back to the human.
- **Starter presets:** the lead drafts a small set from the bank, on a listening
  page; the human keeps, changes or drops each; then the preset goldens are cut.
- **The blend stays in 1.0** (D-050 stands), after the human heard it. The design
  note (`docs/design/morph-blend.md`) comes next.

## D-052 — The blend's four design rules (RATIFIED by poll, 2026-11-02)

Answered on `docs/design/morph-blend.md`, each as recommended:
- **On/off:** horde's per-parameter morph menu is the switch: Blend and the stepped
  hybrid draw per step; Quantum and Exempt send one pattern, today's behaviour.
  Arp adds no setting, so `spec/params.json` and `module_version` do not change.
  **Conditional on horde agreeing;** if they do not, it returns to the human.
- **Ties:** the note keeps its promise. The playing step holds its `t` tie steps
  whatever is drawn; a tie step outside a hold acts as a rest.
- **The draw:** a race among corners, on lane 5, integer only. Raising a corner's
  weight can only move steps to that corner.
- **User patterns:** four preallocated slots, one per corner; `setUserPattern`
  gains a corner (an approved public-interface change).

The chance stays a straight line in the weight, unless listening says otherwise.

## D-053 — The save-any-position contract: flattened patterns; the arp follows horde's morph law (RATIFIED by poll, 2026-11-02)

**The human's contract:** aside from brief crossfades and FX tails, every position on the
morph grid can be saved as its own corner preset. The blend must honour it, and the human
asked for a mix that flattens into one pattern and blends again by the same process.

**Chosen, by poll and in the human's words:**
- **A flattened pattern, stored as layers** (each source with its share; bank patterns by
  id, user patterns by value), rather than a step table. Over the limit: save anyway, drop
  the smallest shares, and say so.
- **"Separate rules for blend and quantum and stepped mode (or just count this as the same
  for stepped and blend) so that arp can follow the global morph setting."** Blend and
  Stepped draw; Quantum and Exempt play one corner's whole pattern. This replaces D-052's
  "the menu is the switch", which misread horde: the menu can only turn it off, and
  `morph.law` defaults to Quantum.
- **Arp's own `seed` drives the draw,** so a saved blend sounds the same in any patch. If
  corners hold different seeds, crossing the flip redraws once (accepted). SPEC §15.7 is
  amended to match.
- **One order stream,** and **repeats count over the whole blend** so that moving the puck
  cannot stop the arp early.

**Amends D-052:** the race's draws are keyed by step content, not by corner. A corner-keyed
draw cannot save exactly (11,182 of 20,000 steps differ, scratch model). The look-ahead
follows the draw, the rule the human heard; a flattened pattern has no source to read.

**Corrected claims:** "moving toward a corner only adds that corner's steps" holds only in
§4.3's weak form. "Nothing in horde's text covers this" was wrong: horde's 1.0 bar has a
MUST row and its format text says the pattern is discrete, so the brief asks to amend them.
The critic's REWORK of revision 1 is applied in `docs/design/morph-blend.md` revision 2.

## D-054 — The critic's three rulings, and compact storage (RATIFIED by poll, 2026-11-02)

The critic's re-check of revision 2 was REWORK. Each answer as recommended:
- **Repeats:** a repeat lasts as long as the longest pattern in the blend, and the count
  never shrinks until the next gesture. This replaces D-053's combined count, which had a
  hole: leaving a corner could shrink it and stop the arp at once.
- **Storage:** a compact form, 5 bytes a step. Any position between four plain corners then
  fits 2 KiB, if the budget counts the whole record (1,963 B measured; horde is asked).
  "Save anyway and say so" stands, now only for blends of saved blends.
- **Arp's other discrete keys:** follow horde's per-key pick, with related settings flipping
  together as groups (scale, transposition, chord, rate). **This replaces D-021's single
  leading-corner rule** and needs horde's agreement.
- **Ties skew the shares,** accepted: a corner's chance equals its weight before ties. This
  qualifies D-050's "a corner's chance is its morph weight".

**Found on the way:** today's `/1` text with one busy user pattern is about 2,630 B with its
record, already over RS-6.12's 2 KiB, blend or no blend.

## D-055 — horde's seq 16 folded in; a build flag; SPEC §9 amended; the blend's CPU first (RATIFIED by poll, 2026-11-03)

**horde's answer (seq 16, horde ADR-357): yes, with a check before it ships.** All seven
questions answered as we asked, except that 4 KiB is a planning figure, ruled with every
module's in horde's B603 (replies due 2026-11-20). The blend ships in 1.0 only if our measured
A/B fits the 2 % slice **and** horde's CPU pass and the morph are done, for which horde has no
date. Otherwise Arp ships the one-value behaviour, the blend follows after 1.0, and saved Blend
patches get a migration. The go or no-go is the human's.

**Chosen, by poll:**
- **Order: the blend's CPU first** (not the recommendation, which was presets and bounds first).
  Enough of the blend is built to measure it; then the presets and bounds. The cost was stated:
  the presets and bounds start later, against the 2026-12-11 cutoff.
- **"Behind your own switch" reads as a build flag, not a setting.** Compiled in only when turned
  on, off until the go or no-go. `spec/params.json`, `module_version` and the presets are unaffected.
  This is our reading of horde's words; our reply asks them to confirm it.
- **SPEC §9 amended now** (with §6 and §12): horde's per-key pick and latch replace D-021's single
  leading corner, and four groups flip together. Arp's duties and output for given settings do not
  change, since horde resolves these values. `spec/params.json`'s note keeps the old wording, because
  editing it would change `module_version`; §9 says it outranks that note.

## D-056 — Arp on flips with the chord group; degrees accepted; a flag-on build in verify (RATIFIED by poll, 2026-11-03)

A critic of D-055's amendment found that per-group flips make new states reachable. Each answer as recommended:
- **`arp_enabled` flips with the chord group,** so the arp and the chord stage are never both off unless a corner
  holds that. Otherwise part of the pad would play nothing with neither corner silent, a state randomize already
  refuses (§15.6). This extends the group horde agreed; our reply asks them to add it.
- **Accepted:** a degree unit landing with `quantize` off, where a degree plays as one semitone. Notes still play.
- **`./verify` gains a flag-on core build and suite** with the CPU step (a protected change, approved here). The
  flag-off suite and digests stay as they are.

**Corrected:** the "about 2,630 B" for today's `/1` format, in D-054, the design and the draft reply, was added up from
two figures, not measured. Measured, with its record: 2,887 B for one busy pattern, 3,431 B with every field written
out. D-055's "the go or no-go is the human's" comes from horde's ROADMAP, B610.


## D-057 — Optional per-key randomize bounds: what a bound means (RATIFIED by poll, 2026-11-05)

horde asked for optional per-key bounds, clamped to the legal range (seq 14, Q2). Each answer as recommended:
- **Which keys:** the nine ranged numbers, the keys with a band: `step_time_us`, `steps`, `gate`, `swing`,
  `vel_fixed`, `vel_random`, `gate_random`, `random_curve`, `repeats`. Step sizes, chord shifts, the root and
  the rate take none.
- **A bound replaces the built-in band,** clamped to the legal range, so a profile may widen as well as narrow.
- **Home stays allowed** when it lies outside the bound: chaos 0 and the keep test return it, so §15.9 holds.
  A bound limits where a new draw lands.
- **The bell's width is unchanged;** the bound only removes candidates.
- **`steps` above 3:** a bound may reach the legal 8. A newly drawn 4–8 gets a size fitted to the span bound,
  like 1–3; home's or the current value above 3 keeps its own shape, as today.

**The lead's defaults, stated, not polled:** a reversed bound is swapped; `repeats`' bound has a floor of 1,
since 0 means "never stops". The design: `docs/design/randomize-bounds.md`. SPEC §15 is amended only after a
critic, by the human's gate.

## D-058 — Randomize bounds: the critic's four questions (RATIFIED by poll, 2026-11-05)

A critic of the design's first revision found D-057's answer on `steps` cannot be carried out: the smallest
step sizes are 5 semitones and 3 degrees, so 5 or more passes always break the two-octave span bound, and the
size pick would find nothing. Each answer as recommended:
- **`steps` stops where a size fits:** a newly drawn count reaches at most the largest count some size still
  fits (4 with today's tables, derived from the data); with a small locked size, as far as the span allows
  (8 with +3). This amends D-057's "may reach 8". The tables are unchanged, so every existing result stands.
- **A drawn count never freezes:** a count is the player's own shape only above the highest count a bound
  could have drawn fresh; with no bound that is "above 3", as today.
- **Must change stays inside the bound;** home outside it returns only through chaos 0 and the keep test.
- **A bound never turns repeats to "never stop"** (0); that value returns only as home's.

## D-059 — Randomize bounds: the three protected changes approved (RATIFIED by poll, 2026-11-05)

The design passed a critic's re-review (ACCEPT WITH FIXES, fixes applied, revision 2). The human approved all
three protected changes it needs: SPEC §15 amended and re-pinned; `Request` gains `bounds`, a public interface
that horde's copy-in and the lab's `arpRandomize` take too; the lab smoke's randomize cases extended to bounds
(`/2`). Each adds checks and weakens none. Built after the blend's CPU measurement, so the machine stays quiet.

## D-060 — The blend follows 1.0, its switch off; the CPU verdict on the estimate; horde's 4,096 B answered (RATIFIED by poll, 2026-11-29)

Asked with 12 days to the 2026-12-11 cutoff, after the idle machine for D-041's absolute figure never came (75 minutes
watched on 2026-11-06, load never under 1.5). Each answer as recommended, bar the first, which was the human's own:
- **The CPU verdict goes on the estimate,** with no idle run now. The human: "I would rather get a working arp wired up than
  an optimized one, unless there's a good argument to optimize it now." There is none: with `ARP_BLEND` off the core is
  byte-identical (D-056's flag-off suite and digests), so the blend's cost is nobody's until the switch goes on. The estimate
  (`traces/2026-11-05-blend-ab-busy.md`, and the additive reading in `traces/2026-11-29-blend-verdict.md`): the native path
  and B++ fit 2 % x4; 16 layers on the 112-key chord on the two-word path, which horde's MSVC Windows build uses, is at the
  line, about 1.93–2.13 % x4, unconfirmed. **The idle run is owed before the switch goes on in any release.**
- **The blend follows 1.0, its switch off** (D-055's fallback). 1.0 ships the one-value behaviour. The built CPU step merges
  behind `ARP_BLEND` default OFF; the `/2` format, capture with a byte limit, the SPEC amendment, the lab, the remaining §5
  invariants and the CPU step's criterion 7 (staggered flips) all move after 1.0. `/2` stays additive, so 1.0 saves load later.
- **Randomize bounds start now** (amends D-059's "built after the blend's CPU measurement"): the measurement no longer gates
  anything. Builds stay niced and at most 4 threads while horde measures.
- **horde's seq 18 (ADR-401, 4,096 B per corner)** is answered for 1.0 with today's `/1` figure, on the blend branch: Arp's own
  part at its widest is 3,415 B with a 64-byte name (3,607 B at worst escaping), `docs/design/state-budget-1.mjs`. With no blend,
  no record can grow past that, so "save anyway" (D-054) is unreachable in 1.0 by construction. The capture plant horde asks for
  belongs to capture and follows it after 1.0.

## D-061 — D-060 corrected on a critic's review; the staggered-flip test stays in 1.0 (RATIFIED by poll, 2026-11-29)

A critic of the branch after D-060 (ACCEPT WITH FIXES, no HIGH) found that D-060's figures and one of its moves were the lead's
errors, not the human's rulings. D-060 stands as ratified; this entry corrects it.
- **The CPU estimate, corrected** (`traces/2026-11-29-blend-verdict.md`): D-060's "+0.02 to +0.22" add came from busy-machine
  absolute times added to idle figures, about twice too large; the busy A/B's ratios are now scaled by D-042's idle figures.
  Only the native 112-key chord clearly fits (1.73 %, worst configuration 1.89 % x4). Native B++ is 1.88 %, worst 2.06 %. On the
  two-word path, which horde's MSVC Windows build uses, both heavy loads are at the line: 1.92-2.18 % by the additive reading, up
  to 2.44 % by the direct ratio (2.52 % on the CPU-time idle figure). **Criterion 6 is not met; it is deferred.** Owed before the
  switch goes on in any release: the idle run on both paths for B++ and the 112-key chord, plus a tie-heavy variant on the 112-key
  load for the peak.
- **horde's 4,096 B, corrected:** with 64-byte names the A19 figure is 3,490 B (3,574 B with booleans as words, 3,830 B at the
  worst printable escaping). D-060's "no record can grow past that" was wrong: names made of control characters could reach
  4,278 B, so our reply asks horde whether its name cap admits them.
- **The staggered-flip test (the CPU step's criterion 7) stays in 1.0, after the bounds** (by poll, as recommended). SPEC §9's
  four flip groups ship in 1.0 with or without the blend. D-060 had moved it after 1.0 with the blend; the poll never asked.
  **Order now:** bounds, the staggered-flip test, presets, the readiness notice.

## D-062 — The staggered-flip session gets a flip check of its own (RATIFIED by poll, 2026-11-29)

A critic of the session (ACCEPT WITH FIXES, one HIGH) found that the CPU step's criterion 4 cannot be met as written: N1 and G1 cannot
see a flip fault, because the harness cuts a block at every flip, so every flip-timing or flip-value fault comes out the same at every
block size and keeps one off per on. The core's existing flip-path plants would all pass the session, and the four plants that fire on it
are not about flips. **Chosen, as recommended:** add a deterministic check of what each flip may do to sounding notes, and require the
existing flip-path plants to fail the session through it. Criterion 4 is amended in ROADMAP. Rejected: accepting the session as an
extra N1/G1 run (little added protection); dropping it.

## D-063 — The factory presets: Init is pure defaults, one shared phrase, a preset gate (RATIFIED by poll, 2026-11-29)

On the lead's draft, `docs/design/factory-presets.md` (Init plus 12 starters):
- **Init stays pure defaults, with the arp off.** Asked whether Init should have the arp on, the human asked whether this was
  horde's init or Arp's, and said horde's init must not default to the arp on. These are Arp's module presets, but horde's init may
  load Arp's Init, so the lead keeps Init byte-equal to the defaults (`enabled` off) to honour that either way. The starters turn it on.
- **One shared phrase** on the listening page (as recommended), so the presets compare.
- **A preset gate in `./verify`** (a protected change, approved as recommended): the rules in ROADMAP's acceptance for the presets.

## D-064 — Three preset fixes before the listening, on a critic's review (RATIFIED by poll, 2026-11-29)

A critic of the built presets (ACCEPT WITH FIXES, no HIGH) found three things that would mislead the listening. Each answer as recommended:
- **Chord Stabs uses scale degrees:** `chord_unit` degrees with shifts 2, 4 and 7 (a third, a fifth, an octave) and `quantize` scale, so
  the stab stays in the song scale. As drafted, +4/+7/+12 semitones on all four keys of the C minor seventh clashed (E natural against
  E flat, B natural against B flat).
- **The shared phrase presses the chord out of order** (G3 C3 B♭3 E♭3), so `played` order is heard; pressed bottom to top, Played
  Tresillo sounded the same as `up`. Only order-following presets change.
- **Stride Bass uses `octave_leap`**, so every note-playing bank pattern is heard once; the draft's coverage sentence was wrong
  (`octave_leap` unused, `accent_one` twice).
Also recorded: the `names` map's keys are written `arp.<key>`, like the Preset's (the lead's reading of seq 10/14); horde confirms it,
and horde's own byte form (key order, number format) for B550's round-trip, in the readiness notice.

## D-065 — The core reads and writes the user pattern's text (RATIFIED by poll, 2026-11-29)

A player's own step pattern is saved inside horde presets as `arp-user-pattern/1` text, embedded by value (D-034, Q-H6). horde's
seq 10 says horde never parses it and `setUserPattern` validates it on load, but `setUserPattern` takes a struct and the core had no
text format, so a saved user pattern could not load in horde 1.0 (found by the presets' implementer). **Chosen, as recommended:** a
reader and a writer in the core, public (an interface addition), off the audio thread, standard library only, its canonical form
matching the lab's export. Rejected: asking horde to parse it (two implementations of one format, against horde's "never parses it");
deferring user patterns in presets past 1.0.

## D-066 — The listening sign-off: Stride Bass back to accent_one, octave_leap to Climb; the latch toggle after 1.0 (RATIFIED by poll, 2026-11-29)

The human heard all 32 renders of the shipped core (the 19 feature scenarios and the 13 presets): 27 "sounds right", 4 "not sure",
1 "something's off" (`traces/2026-11-29-listening-signoff.md`). Each answer as recommended:
- **Stride Bass returns to `accent_one`;** with `octave_leap` every other chord fell an octave below the bass (E♭2 G2 B♭2 under C3).
  **Two-Octave Climb takes `octave_leap`,** where one line leaps by octaves, so every note-playing bank pattern is still heard once.
  Amends D-064's third point.
- **Re-pressing a latched note to release it becomes optional after 1.0,** not in it: a new setting changes `spec/params.json` and so
  the `module_version` every horde preset carries, twelve days before the cutoff. A post-1.0 item.

## D-067 — The lab's pattern reader is brought to SPEC §4.6 (RATIFIED by poll, 2026-11-29)

A critic of D-065's reader (ACCEPT WITH FIXES, no HIGH) found the lab's CORE reading hand-edited pattern text more loosely than SPEC
§4.6: `"pick":"3"` as 3 (SPEC: "anything else is read as order"), numbers coerced JavaScript-style (`"vel":"50"` as 50), booleans by
`!!` (`"tie":"false"` as true). Neither the lab nor the core writes such text. **Chosen, as recommended:** make the lab's reader as
strict as SPEC and the core before 1.0 (CLAUDE.md §Domain: the lab's core keeps matching the spec), so any file reads the same in
both. Rejected: a recorded permanent difference. Also: criterion 3's wording amended to match the rule (malformed text refused;
well-formed wrong-typed or out-of-range fields read by default-or-clamp).

## D-068 — The re-listen passed; the preset goldens are pinned like the bank's (RATIFIED by poll, 2026-12-07)

The human re-heard the two presets D-066 changed (Two-Octave Climb on `octave_leap`, Stride Bass on `accent_one`) and marked both
"sounds right" (2 of 2; `traces/2026-11-29-listening-signoff.md`), so all 13 factory presets are kept. `tools/core_golden.sh` cuts only
the bank-pattern goldens, so cutting the preset goldens needs a generator, a check in `tools/core_test.sh` (a gate `./verify` runs) and
new files under the protected `tests/core/goldens/`: the human approved all three. **Chosen, as recommended:** pin each preset as the
bank patterns are pinned (D-046): one file per preset, the preset loaded from its file through the core's own parameter API (the loader
the preset gate uses) and played over the shared phrase the human heard, at the bank goldens' sample rates and block sizes, on both
int128 paths, with a must-fail plant per preset. Rejected: one run per preset (misses a rate- or block-specific fault); no preset goldens
(nothing would catch a core change that moves a preset's sound through a combination of settings).

## D-069 — The preset goldens end at beat 19; Weave's render tail is padding (RATIFIED by poll, 2026-12-07)

A critic of D-068's preset goldens (ACCEPT WITH FIXES, no HIGH) found criterion (a)'s "exactly as `arp_render` plays it" not literally
true: the renderer pads its run to whole 256-sample blocks (`tests/core/render.cpp`, `nBlocks`), the goldens stop at exactly 19 beats in
samples. Inside the phrase every event agrees; after it, Legato Weave's render (latch `replace`, 1/8) plays one more step on beat 19
(a 2.8 ms G3 at 44.1 kHz, ended by the reset), and in every preset the render's reset terminals land up to 255 samples later. No fix
keeps the renders byte-identical at every rate. **Chosen, as recommended:** the goldens pin the phrase to beat 19; the render's tail is
a padding artefact, stated in the trace, the goldens' header and ROADMAP; the renders stay as heard. Rejected: trimming all 13 renders.
