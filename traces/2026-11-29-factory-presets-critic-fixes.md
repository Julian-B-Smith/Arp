# factory-presets-critic-fixes — D-064 presets and phrase, and the critic's fixes (M1, L1, L2, L4, L6, L7)

- **Queue item:** ROADMAP T-007 item 3 (B550); D-064; critic review of d091bfc (ACCEPT WITH FIXES, no HIGH).
- **Record for the previous round (L7):** `./verify fast` exit 0 at d091bfc (2026-11-29T17:09Z), `.harness/last-verify.json` tree 387316aa606e463e6db1fad9eb6777eb462d42c7. The trace of that round named no result; this entry records it.
- **What changed:**
  - D-064 presets: Chord Stabs in scale degrees (`chord_unit` degrees, shifts 2 / 4 / 7 on slots 1-3, `quantize` scale, `scale_source` global); Stride Bass on `octave_leap`. Checked against SPEC §14 ("In degrees: start from h's nearest in-scale key (ties lower) and move shift in-scale keys"; one quantize switch snaps every chord key) and §4.7: with C natural minor (7 degrees per octave) shifts 2, 4, 7 are a third, a fifth and an octave, all in scale; the held C Eb G Bb are already in scale, so the snap changes nothing. As intended.
  - D-064 phrase: the chord is pressed G3 C3 Bb3 Eb3 (the re-strike too); description text says so. The page text now also says Init's quiet sine is not a sound to judge and that `enabled` (on in every preset but Init) is not listed; the manifest comment is corrected.
  - M1: the blobs rule read `names.get("pattern")`; it now reads `arp.pattern`, and requires `blobs` to be exactly `{"arp.userPattern": <text>}`. A must-PASS control shows a correct user-pattern blob accepted by `wellformed`; a plant refuses a blob with a wrong key.
  - L1: the enum-in-absolute and continuous-in-absolute plants must now name "is in absolute". L2: plants for a JSON `true` where a bool belongs (rule `legal` and rule `core`, "not an integer") and for `names` placed inside `preset`.
  - L6: `run_core` rebuilds `arp_preset_check` once per run (`cmake --build build/core --target arp_preset_check`; `core_test.sh build` if the tree was never configured), so a standalone `--check` never uses a stale binary.
- **Not done (reported):** M1's second half, handing a blob to the core's `setUserPattern`: the core has no text parser for `arp-user-pattern/1` (only the spec describes it; the lab and render.cpp transcribe by hand), so that needs a parser, more than a small change. No factory preset uses `user`, so nothing is unchecked today; the flat loader ignores blobs.
- **Evidence:** `gen_presets.py --check` PASS; `--plant`: 44 plants plus the must-pass control, "every plant was detected".
- **Verify:** this round's result is in the lead's report (`.harness/last-verify.json` at the commit's hash).
- **Open questions:** a parser for the user-pattern blob in the core (or horde's side) before any preset uses `pattern = user`.
