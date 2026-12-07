# Factory presets: the lead's draft (B550, D-051)

> Lead's draft, 2026-11-29; its three open questions ruled the same day (D-063). Corrected the same day: preset 12 used
> `trigger_pulse`, which plays no notes, so it rendered silent; it now uses `bar_trigger`. D-051's process: the lead drafts a small set from the bank, the human hears each one rendered by the
> shipped core on a listening page and keeps, changes or drops it, and then the preset goldens are cut.
>
> **Status.** Ratified: Init is pure defaults with the arp off, the one shared phrase and the preset gate (D-063); the critic's three fixes: Chord Stabs on scale degrees, the chord pressed out of order, `names` keys written `arp.<key>` (D-064); Stride Bass back on `accent_one` and Two-Octave Climb on `octave_leap` after the listening (D-066); pinning all 13 presets as goldens over the shared phrase (D-068), ending at exactly beat 19 (D-069). Everything else here is the lead's draft, not separately ratified. Last verified 2026-12-07: this status paragraph against DECISIONS.md D-063..D-069; the rest of the document was not re-read in that pass.

## The format (horde's seq 10, amended by seq 14)

One JSON file per preset, `"format": "horde.module-preset/1"`, `module` `arp`, `module_version` = sha256 of `spec/params.json`, a stable
`origin_id` (`arp.factory.<id>`), a `name`, and `preset: {scope: "arp", values, basis, absolute}` plus a `names` map:

- the 7 continuous keys go in `values`, each with `basis` 0;
- the 11 enum keys go in `names` by name (rate by its main division name, `pattern` by bank id or `user`), not in `absolute`;
- every other key goes in `absolute`: ints as themselves, bools as 0 or 1;
- **every key is present** in every preset, so a later default change never changes one;
- no `blobs` unless a preset uses `pattern = user` (none in this draft);
- save, load and save again is byte-identical (B550 closes on that).

## The set: Init plus 12 starters

Each starter turns `enabled` on and changes only what the table lists; every other key is at its `spec/params.json` default. Each one is there to show one
thing the arp does, and together they cover every bank pattern that plays notes (all but `trigger_pulse`), 11 of the 16 order styles, transposition in both
units, the chord stage, quantize, swing, randomness, latch, repeats and the trigger lanes. (Corrected, D-064: the first text said this
while `octave_leap` was unused and `accent_one` used twice.)

| # | name | `origin_id` | what changes from the defaults | what it shows |
|---|---|---|---|---|
| 0 | Init | `arp.factory.init` | nothing: every key at its default, so the arp is **off** (D-063) | the defaults, as horde's own init may load it |
| 1 | Two-Octave Climb | `arp.factory.climb` | `steps` 1 (`step_size` +12), `pattern` octave_leap | transposition passes, an octave leap (D-066) |
| 2 | Bounce Gallop | `arp.factory.gallop` | `order` bounce, `pattern` gallop, `gate` 70 | a step pattern over an order style |
| 3 | Offbeat Pluck | `arp.factory.offbeat` | `pattern` offbeat, `gate` 35 | short gates, rests |
| 4 | Played Tresillo | `arp.factory.tresillo` | `order` played, `pattern` three_three_two, `gate` 60 | playing order, a 3-3-2 accent |
| 5 | Swung Shuffle | `arp.factory.shuffle` | `order` shuffle, `swing` 600, `vel_random` 25, `gate` 55 | swing and seeded randomness |
| 6 | Legato Weave | `arp.factory.weave` | `order` converge, `pattern` tied_legato, `rate` 1/8, `gate` 110, `latch` replace | ties, long gates, latch |
| 7 | Rolling Walk | `arp.factory.walk` | `order` chord_walk, `pattern` roll_end, `gate` 70 | chord hits inside a run, ratchets |
| 8 | Sparse Sparkle | `arp.factory.sparkle` | `order` random, `pattern` sparse_chance, `rate` 1/32, `steps` 2, `vel_random` 40, `gate` 50 | probability, range, fast rate |
| 9 | Scale Pairs | `arp.factory.pairs` | `order` pairs, `rate` 1/8T, `quantize` scale, `steps` 2, `step_size` +2, `step_unit` degrees | dyads, triplets, degree steps in the song scale |
| 10 | Stride Bass | `arp.factory.stride` | `order` stride, `pattern` accent_one, `rate` 1/8, `gate` 60, `repeats` 4 | bass and chord, a pattern that stops (D-066) |
| 11 | Chord Stabs | `arp.factory.stabs` | `chord_enabled` on, `chord_unit` degrees, `chord_shift1` 2, `chord_shift2` 4, `chord_on3` on, `chord_shift3` 7 (a third, a fifth and an octave up, in scale degrees), `quantize` scale, `order` chord, `pattern` accent_one, `rate` 1/8, `gate` 40 | the chord stage, in the song scale (D-064) |
| 12 | Pedal Bar | `arp.factory.pedal` | `order` pedal_low, `pattern` bar_trigger | a pedal tone, a trigger on each bar (lane 1) |

Names are our own, generic and descriptive (clean-room, CLAUDE.md §Domain).

## Ruled (D-063, 2026-11-29)

1. **Init is pure defaults, the arp off.** The human does not want horde's init patch to have the arp on, and horde's init may load
   Arp's Init; the starters turn it on.
2. **One shared listening phrase** for every preset: a held C minor seventh chord (C3 E♭3 G3 B♭3, pressed in the order G3 C3 B♭3 E♭3 so
   that `played` order is heard, D-064) for two bars, a re-strike, then a
   two-note dyad (C3 G3) for one bar, at 120 BPM in 4/4, with horde's song scale C natural minor for the presets that quantize.
3. **A preset gate in `./verify`** (a protected change, approved).
