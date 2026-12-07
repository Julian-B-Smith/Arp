# factory-presets-keys-pedal — `arp.<key>` keys everywhere, preset 12 is Pedal Bar

- **Queue item:** ROADMAP T-007 item 3 (B550), amending trace 2026-11-29-factory-presets.md (reading (a) there is superseded).
- **Why:** the lead ruled (from horde's seq 10: "your key `order` is `arp.order`") that every key in `preset.values`, `preset.basis`, `preset.absolute` and `names` is
  `arp.<key>`, with `names` still a top-level sibling of `preset`; and (design note corrected) preset 12 is Pedal Bar: `pedal_low` + `bar_trigger`.
- **What changed:** `tools/gen_presets.py` (build, canonical order, the keys rule strips and requires the prefix; plants moved to prefixed keys; new plants: a bare key in
  values, in names, in absolute (rule `keys`, "prefix") and a bare key refused by the core loader (rule `core`, "unknown key")); `tests/core/preset_load.h` (requires `arp.`,
  strips it, refuses a bare key); `presets/source.json` (id `pedal`, name "Pedal Bar", `bar_trigger`); 13 files regenerated; `CODEMAP.md` row for the presets.
  `structure_gate`'s list in `./verify` left alone (editing it exceeds D-063's approved preset_gate).
- **Evidence:** `gen_presets.py --check` PASS; `--plant` "every plant was detected" (40 plants); `render_listening.sh --check` PASS, preset-12 now 63 notes, 6 triggers.
- **Verify:** see the lead's report (final `./verify fast` hash recorded in `.harness/last-verify.json`).
- **Open questions:** horde to confirm `arp.<key>` in `names` in the readiness notice.
