# 2026-11-29 — the human's listening sign-off of the shipped core, and what each "not sure" was

- **Queue item:** ROADMAP T-007, the M3 listening sign-off, and the presets' criterion (4) (D-063). Origin: Arp lead session, from the
  human's "Copy summary" of `lab/listen.html`, 2026-11-29 (renders of `m3/factory-presets` at 3c93a6c).
- **Result:** 32 scenarios, all answered: 27 "sounds right", 4 "not sure", 1 "something's off". All 13 presets answered; 11 "sounds
  right", Offbeat Pluck "not sure" ("hard to judge without context but probably fine"), Stride Bass "something's off".
- **Each "not sure" or "off", investigated against the renders (`build/listen/manifest.json` and the WAVs):**
  - **12-restart, "restart on bar follows a strange pattern":** the scenario's settings, not a fault. At `rate` 3/16 a 4/4 bar holds
    5⅓ steps, so restart `bar` begins the 8-step `three_three_two` again after 5-6 steps each bar, on an offset that shifts against
    the beat: the rule working (the bar chooses which step, the grid chooses when). A straight rate would make the demo clearer.
  - **14-triggers, "a signal, not a pitched thing?":** correct. A trigger is `Trigger{lane 1-8, sample}` for horde to route to other
    modules; the page sonifies each lane as a click pitch only to show when it fires. The scenario uses four of the eight lanes.
  - **15-latch-pedal (sounds right), "make re-pressing a latched note to release it optional":** a feature request; ruled after 1.0 (D-066).
  - **16-dense, "a strange squeaking pattern":** part of the arpeggiation. `roll_end` ends each cycle with a ratchet burst; at 1/32T and
    174 BPM each ratchet note lasts about 5.7 ms (the shortest note in the render), which the test synth renders as a chirp. Count and
    timing are as the core emits them.
  - **preset-10-stride, "an audible note not represented":** a spectrum of the WAV at the notes and in the gaps shows only the drawn
    notes and their partials, plus each note's release tail (about 50 ms, drawn nowhere). With `octave_leap` every other chord fell an
    octave below the bass (E♭2 G2 B♭2 under C3), heard as a second, lower bass. Ruled: Stride back to `accent_one`, `octave_leap` to
    Two-Octave Climb (D-066). Both are re-rendered for one more listen.
- **Verify:** `./verify fast` on the commit that carries this trace and D-066 (result in the PR).
- **Re-listen, 2026-12-07 (D-068):** the two presets D-066 changed, re-rendered from `m3/factory-presets` at 8da0b38 (a second render
  byte-identical) and served as a two-card page: Two-Octave Climb "sounds right", Stride Bass "sounds right" (2 of 2). All 13 presets kept;
  the preset goldens follow (D-068).
