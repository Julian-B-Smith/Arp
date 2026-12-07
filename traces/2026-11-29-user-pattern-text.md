# user-pattern-text — the core reads and writes the user pattern's `arp-user-pattern/1` text (D-065)

- **Queue item:** ROADMAP "The user pattern's text in the core (D-065, 2026-11-29; 1.0)", criteria 1-4. Branch `m3/pattern-text`, base efba42d.
- **Why:** horde stores a player's pattern as this text inside Arp's module preset and never parses it, but the core had only the struct entry
  `setUserPattern`. D-065 chose a public reader and writer in the core whose canonical form is the lab's export.
- **What changed:** `core/include/arp/user_pattern_text.h` + `core/src/user_pattern_text.cpp` (`arp::readUserPattern(text) -> {ok, pattern, name, reason}`,
  `arp::writeUserPattern(pattern, name, saved = {})`, a private bounded JSON reader: 64 KiB input cap, depth 32, strings kept to 1 KiB, numbers via
  strtod over a built `<digits>e<exp>` string so overflow is infinity, never UB). `core/include/arp/pattern.h` gained `normPick` and
  `validatedUserPattern`, MOVED from `core.cpp` unchanged so the reader and `setUserPattern` apply one function (no behaviour change; digests and goldens
  untouched). Known answers: `tools/user_pattern_known.mjs` slices the lab's own `checkFormat` / `normalizePattern` / `toFile` / `userObj` out of
  `lab/arp-lab.html` (not edited) and pins what they do to 287 texts in `tests/core/user_pattern_known.txt`; `tools/core_test.sh` runs the tool (current-ness
  of the pin, with plants) and `tests/core/test_user_pattern_text.cpp` makes the core reproduce every line (reading and the lab's Export bytes). Copy-in list,
  CMake source list, `tools/core_digest.sh` (ARP_NO_USER_TEXT for old revisions), `shipped_smoke.cpp` (so the copy-in omission plant has a caller) updated.
- **Disagreements, SPEC 4.6 vs the lab (SPEC won; lab unchanged; each asserted in the suite as UT4):**
  1. `pick` as the STRING "3": SPEC says anything but the four names or an integer 1-8 is `order`; the lab reads "3".."8" as numbers.
  2. A field of the wrong type (`"vel":"50"`, `"on":null`, `"tie":1`): SPEC "an invalid field becomes its default"; the lab coerces JavaScript-style
     (Number("50") = 50, `!!null` = false).
  Where SPEC is silent and I mirrored the lab (reported, not decided): a text with no `steps[]` is refused ("no steps[]"; SPEC's "padded to length" could
  read as all-padded); `length` present but not a number is 1, absent is the step count; names are trimmed with JavaScript's whitespace set and cut to 60
  UTF-16 units. Differences that are bounds of the core, not of SPEC: >64 KiB, nesting >32, an escaped lone surrogate, invalid UTF-8 are refused (the lab
  accepts); a BOM is skipped (the lab's file import strips it, JSON.parse refuses it); a 60th unit that splits a surrogate pair is cut before the pair (the
  lab keeps half). The writer takes an optional `saved` string because the lab's export carries a wall-clock date and the core reads no clock.
- **Evidence consulted:** SPEC 4.3, 4.6; spec/bank/starter.json step_defaults; lab/arp-lab.html (FORMAT, checkFormat, normalizePattern, toFile, loadPattern,
  `_userFill`, `normPick`); core.cpp `validated`; docs/horde-copy-in.md and tools/core_test.sh copy-in audit; tools/lab_smoke.mjs slicing; D-065.
- **Alternatives rejected:** a hand-written copy of the lab's readings in C++ (would not follow the lab; slicing does); a second validation in the new
  file (drift; the move to pattern.h leaves one); editing ./verify (core_test.sh already runs under it); refusing a missing `steps[]` as padded (SPEC silent).
- **Plants (all fired):** reader/writer fault switches `acceptAnyFormat unknownFieldFatal lengthFromSteps noPad noValidate pickStringDigits wrongTypeFatal
  noRound nonFiniteClamps noDepthLimit noInputCap noUtf8Check eofClosesContainers trailingGarbageOk noNameCap writeAllFields writeNoEscape writeNoValidate`,
  each beside its rule check (UT2) and 12 of them also against the whole known file (UT1); the known-file tool's own plants (flipped answer, missing case,
  renamed case, sliced reader with the format rule removed). The core_test copy-in omission plant first failed (nothing called the new file) and passed once the smoke did.
- **Verify:** `ARP_JOBS=4 nice -n 10 ./verify fast` on the committed tree, exit 0, `.harness/last-verify.json` git 446aa62 (see the report for the verbatim line).
  Flag-off stream digests, bench digests and the bank goldens are the committed files, unchanged, and match (core_test.out: bench digest, golden and goldens lines PASS).
- **Open questions:** the three silent-SPEC choices above want a ruling (an amendment note in docs/spec-errata.md is the lead's call; spec/ is pinned and untouched).
  The name's UTF-16 cut and JS trim set are lab behaviour mirrored from the code, not from SPEC.
