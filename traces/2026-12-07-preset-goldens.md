# preset-goldens — the 13 factory presets pinned like the bank patterns

- **Queue item:** T-007 item 3, criterion (5) (D-068)
- **Why:** what the shipped core plays for each factory preset is now pinned in tests/core/goldens/presets/<stem>.txt and checked on both int128 paths, so a change that moves a preset's play reads red under that preset's name. The shared phrase is defined once (tests/core/preset_phrase.h) and used by arp_render and the generator.
- **Evidence consulted:** tests/core/goldens.cpp, tools/core_golden.sh, tools/core_test.sh (golden block), tests/core/preset_load.h, tests/core/render.cpp (buildPresetScenarios, run), ROADMAP T-007 (5) a-e, D-046/D-063/D-068.
- **Alternatives rejected:** a separate generator file (the mode in goldens.cpp reuses the hashing and excerpt code); a core_test.sh copy of the golden block for presets (golden_suite parameterises the one block, bank output lines unchanged); re-cutting the bank goldens (core_golden.sh cut rewrites their header line, reverted: bank files stay byte-identical).
- **Verify:** core_test.sh green (both int128 paths, 13/13 preset plant); render_listening before/after diff -r identical (65 files); ./verify fast result in .harness/last-verify.json.
- **Open questions:** core_golden.sh cut rewrites the header line of the bank goldens as well (pre-existing behaviour); a future presets-only cut has no flag for it. The generator now links core/src/randomize.cpp, so cutting the BANK from a REV older than randomize.cpp no longer builds.
