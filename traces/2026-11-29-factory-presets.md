# factory-presets — the 13 factory presets as horde files, a preset gate in ./verify, and the listening renders

- **Queue item:** ROADMAP T-007 item 3, "Init and starter presets (B550)", acceptance (1)-(3); D-051, D-063. (4)-(5) are the human's and later.
- **Why:** D-063 ruled the 13 presets of `docs/design/factory-presets.md` (Init, the arp off, plus 12 starters) and a protected preset gate. The presets are
  generated from one source so that no file is hand-typed, and the gate makes every rule of the acceptance fire on a plant before it gates anything.
- **What changed:**
  - `presets/source.json` (the one source: id, name, only the keys that differ from the defaults) and `presets/factory/<id>.json` (13 generated files).
  - `tools/gen_presets.py`: `--write`, `--check` (rules wellformed, module_version, keys, legal, origin, canonical, source, core), `--plant` (36 plants, exit 3 +
    "every plant was detected"), `--flat` (the loader's input). Canonical form: 2-space indent, fixed key order, ints as ints, trailing newline.
  - `tests/core/preset_load.h` + `preset_check.cpp` (target `arp_preset_check`): load each preset into the SHIPPED core with `rnd::setParam`, read back with
    `rnd::getParam`, names resolved only through the core's own tables (`kOrderNames`, `kRateNames`, ...). `core/` is untouched: `randomize.h` already
    offers `ParamId`, `paramName`, `setParam` (clamps), `getParam`, `validSettings`.
  - `tests/core/render.cpp` / `tools/render_listening.sh`: one scenario per preset (`preset-NN-<id>`) over the ruled phrase, loaded by the same `preset_load.h`;
    the listening page needs no change (it lists every manifest scenario with its verdict controls). `ARP_JOBS` caps the build's jobs.
  - `./verify`: a `preset_gate` function (plants first, then the check) and one line in `fast()`, after `manual_gate`.
- **Readings I had to make (flagged to the lead, not ruled):** (a) `names` is a top-level sibling of `preset` ("beside the Preset"), keys are bare (`order`, the
  scope is in `preset.scope`); (b) octaves: C4 = key 60, so C3 = 48; (c) the "re-strike": the chord released at beat 7.75 and pressed again at beat 8, held one bar,
  a pause, the dyad for one bar (phrase 19 beats); (d) Init is rendered with the held keys audible as a quiet sine (the arp is off, so it would be silent).
- **Evidence consulted:** `docs/design/factory-presets.md`; ROADMAP T-007 item 3; `integrations/hypersaw/notice-preset-format.md` (seq 10) and
  `response-preset-format-and-randomize.md` (seq 14); `spec/params.json`, `spec/bank/starter.json`; `core/include/arp/randomize.h`, `types.h`;
  `tests/core/render.cpp`, `tools/render_listening.sh`, `lab/listen.html`, `verify`, `tools/gen_manual_params.py` (the plant style).
- **Observations for the lead:** `pedal` (pedal_low + trigger_pulse) renders 0 notes and 20 triggers: `trigger_pulse` is "no notes; fires lane 1 on every beat"
  (spec/bank/starter.json), so no pedal tone is heard, only the triggers; Init renders 0 arp notes by design.
- **Alternatives rejected:** a JSON parser in C++ (a flat line format from the Python side is smaller, and the C++ side still decides names, ranges and clamping);
  a keyed setter added to `core/` (not needed: `setParam` / `getParam` by `ParamId` is the core's own API); hard-coding "13" in a rule (the source is the list).
- **Verify:** `./verify fast` on the committed tree 82393b6, exit 0; `.harness/last-verify.json`: `{"target":"fast","exit":0,"git":"82393b6","ts":"2026-11-29T16:59:18Z","tree":"84558f1d881ae8c5eb8f6435e5b9868542a03059","tree_start":"","gates":[]}`. This trace is committed after it, so HEAD is one commit later (trace only).
- **Open questions:** the four readings above; whether `names` should sit inside `preset` for horde's loader (seq 14 says "beside the Preset in horde's corner record").
